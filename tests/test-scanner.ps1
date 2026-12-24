# PowerShell 7. All test game files are synthetic, with no executable code.
param([switch]$UseRelease, [switch]$COD4, [switch]$Menu, [switch]$Preview)
$ErrorActionPreference = 'Stop'
$toolName = if ($COD4) { 'COD4-Ultrawide-patcher.exe' } else { 'WaW-Ultrawide-patcher.exe' }
$gameFile = if ($COD4) { 'iw3sp.exe' } else { 'CoDWaW.exe' }
$mpFile = if ($COD4) { 'iw3mp.exe' } else { 'CoDWaWmp.exe' }
. (Join-Path $PSScriptRoot 'paths.ps1')
$id = if ($COD4) { 'COD4' } else { 'WaW' }
$name = Get-PatcherPath $id -UseRelease:$UseRelease
$work = Join-Path ([IO.Path]::GetTempPath()) ('waw-test-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)
$tool = Join-Path $work $toolName
$target = Join-Path $work $gameFile
$backup = $target + '.bak'
$other = Join-Path $work $mpFile
$mw = Join-Path $work 'iw4sp.exe'
function New-WawFixture {
    $bytes = [byte[]]::new(8192)
    function Set-Number([int]$offset, $value) {
        [BitConverter]::GetBytes($value).CopyTo($bytes,$offset)
    }
    Set-Number 0 ([uint16]0x5a4d)
    Set-Number 60 128
    Set-Number 128 0x4550
    Set-Number 132 ([uint16]0x14c)
    Set-Number 134 ([uint16]1)
    Set-Number 148 ([uint16]224)
    Set-Number 150 ([uint16]0x102)
    Set-Number 152 ([uint16]0x10b)
    [Text.Encoding]::ASCII.GetBytes('.rdata').CopyTo($bytes,376)
    Set-Number 392 7680
    Set-Number 396 512
    Set-Number 412 0x40000040
    [Text.Encoding]::ASCII.GetBytes($gameFile).CopyTo($bytes,544)
    [Text.Encoding]::ASCII.GetBytes("r_aspectRatio`0").CopyTo($bytes,560)
    Set-Number 1024 ([single](4/3))
    Set-Number 1040 ([single](16/10))
    Set-Number 1060 ([single](16/9))
    Set-Number 7000 ([single](16/9)) # unrelated constant
    return ,$bytes
}
function Assert-Waw($ok, $description) {
    if (-not $ok) { throw "FAILED $description" }
    Write-Output "PASS $description"
}
function Confirm-Refusal([scriptblock]$action, $reason) {
    try { & $action | Out-Null }
    catch {
        if ($_.Exception.GetBaseException().Message -notlike "*$reason*") { throw }
        Write-Output "PASS refused $reason"
        return
    }
    throw "Failed to reject $reason"
}
function Get-Detected { $detect.Invoke($null,$null) }
function Set-WawPreset([int]$from,[int]$to) { $change.Invoke($null,[object[]]@($from,$to)) }
function Get-Digest([byte[]]$data) { [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($data)) }
try {
    Copy-Item -LiteralPath $name -Destination $tool
    $asm = [Reflection.Assembly]::LoadFrom($tool)
    if ($asm.Location -ne $tool) { throw 'Start a new PowerShell session.' }
    $game = $asm.GetType('Game',$true)
    $flags = [Reflection.BindingFlags]'Static,NonPublic'
    $detect = $game.GetMethod('Detect',$flags)
    $change = $game.GetMethod('Change',$flags)
    $stock = New-WawFixture
    $hash = Get-Digest $stock
    [IO.File]::WriteAllBytes($other,$stock)
    [IO.File]::WriteAllBytes($mw,$stock)
    Confirm-Refusal { Get-Detected } $(if ($COD4) { 'beside iw3sp.exe' } else { 'same folder' })
    # A multiplayer filename and the game's display title alone are ambiguous.
    $ambiguous = $stock.Clone()
    [Array]::Clear($ambiguous,544,16)
    [Text.Encoding]::ASCII.GetBytes($mpFile).CopyTo($ambiguous,544)
    [IO.File]::WriteAllBytes($target,$ambiguous)
    Confirm-Refusal { Get-Detected } 'Unrecognized'
    $title = if ($COD4) { 'Call of Duty 4' } else { 'World at War' }
    [Text.Encoding]::ASCII.GetBytes($title).CopyTo($ambiguous,640)
    [IO.File]::WriteAllBytes($target,$ambiguous)
    Confirm-Refusal { Get-Detected } 'Unrecognized'
    [IO.File]::WriteAllBytes($backup,$ambiguous)
    $oldPatch = $ambiguous.Clone()
    [BitConverter]::GetBytes([single](32/9)).CopyTo($oldPatch,1060)
    [IO.File]::WriteAllBytes($target,$oldPatch)
    Assert-Waw ((Get-Detected) -eq 4) 'older patch recognized for recovery'
    Confirm-Refusal { Set-WawPreset 4 0 } 'Only Restore original'
    Set-WawPreset 4 -1
    Assert-Waw ((Get-FileHash -LiteralPath $target).Hash -eq (Get-Digest $ambiguous)) 'older patch can still restore'
    Assert-Waw ((Get-Detected) -eq -1) 'legacy original recognized after restore'
    Confirm-Refusal { Set-WawPreset -1 4 } 'Only Restore original'
    [IO.File]::Delete($backup)
    if ($COD4) {
        foreach ($wrong in @('iw3mp.exe','CoDWaW.exe','iw5sp.exe')) {
            $bad = $stock.Clone()
            [Text.Encoding]::ASCII.GetBytes($wrong).CopyTo($bad,544)
            [IO.File]::WriteAllBytes($target,$bad)
            Confirm-Refusal { Get-Detected } 'Unrecognized'
        }
        $table = $stock.Clone()
        foreach ($n in -3..3) {
            [BitConverter]::GetBytes([single](256/(144+$n))).CopyTo($table,1060+4*$n)
        }
        [IO.File]::WriteAllBytes($target,$table)
        Confirm-Refusal { Get-Detected } 'No supported'
        $textSection = $stock.Clone()
        $textSection[415] = 0x60
        [IO.File]::WriteAllBytes($target,$textSection)
        Confirm-Refusal { Get-Detected } 'Unrecognized'
        $outside = $stock.Clone()
        [Array]::Clear($outside,1040,4)
        [BitConverter]::GetBytes([single](16/10)).CopyTo($outside,1576)
        [IO.File]::WriteAllBytes($target,$outside)
        Confirm-Refusal { Get-Detected } 'No supported'
    }
    foreach ($pos in @(0,132,544,560,415,1040,1060,393)) {
        $bad = $stock.Clone()
        $bad[$pos] = 0
        [IO.File]::WriteAllBytes($target,$bad)
        Confirm-Refusal { Get-Detected } $(if ($pos -in 1040,1060) { 'No supported' } else { 'Unrecognized' })
    }
    $bad = $stock.Clone()
    [BitConverter]::GetBytes([single](16/9)).CopyTo($bad,1100)
    [IO.File]::WriteAllBytes($target,$bad)
    Confirm-Refusal { Get-Detected } 'Multiple possible'
    Assert-Waw (!(Test-Path -LiteralPath $backup)) 'no backup or writes during detection'
    [IO.File]::WriteAllBytes($target,$stock)
    Assert-Waw ((Get-Detected) -eq -1) 'initial 16:9 state'
    $bad = $stock.Clone()
    $bad[4000] = 1
    [IO.File]::WriteAllBytes($target,$bad)
    Confirm-Refusal { Set-WawPreset -1 0 } 'game file changed'
    [IO.File]::WriteAllBytes($target,$stock)
    $ratios = @((2560/1080),(3440/1440),(3840/1600),(3840/1200),(5120/1440))
    for ($i=0; $i -lt $ratios.Count; $i++) {
        Set-WawPreset ($i-1) $i
        $expected = $stock.Clone()
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected,1060)
        Assert-Waw (((Get-Detected) -eq $i) -and ((Get-FileHash -LiteralPath $target).Hash -eq (Get-Digest $expected)) -and
            ((Get-FileHash -LiteralPath $backup).Hash -eq $hash)) "preset $i exact output and pristine backup"
    }
    [IO.File]::Delete($backup)
    Confirm-Refusal { Set-WawPreset 4 -1 } 'No supported'
    [IO.File]::WriteAllBytes($backup,$bad)
    Confirm-Refusal { Set-WawPreset 4 -1 } 'differ outside'
    Assert-Waw ((Get-FileHash -LiteralPath $target).Hash -eq (Get-Digest $expected)) 'bad backup left patch unchanged'
    [IO.File]::WriteAllBytes($backup,$stock)
    Set-WawPreset 4 -1
    Assert-Waw ((Get-FileHash -LiteralPath $target).Hash -eq $hash) 'original restored byte for byte'
    Assert-Waw (((Get-FileHash -LiteralPath $other).Hash -eq $hash) -and
        ((Get-FileHash -LiteralPath $mw).Hash -eq $hash)) 'other games and multiplayer untouched'
    Assert-Waw ((Get-ChildItem -LiteralPath $work -Filter '*.tmp').Count -eq 0) 'no staging file left behind'
    if ($Menu) {
        # The restored fixture can exercise the full menu without a Steam installation.
        $opts = @('-Game',$id,'-OriginalFile',$target)
        if ($UseRelease) { $opts += '-UseRelease' }
        if ($Preview) { $opts += '-Preview' }
        & (Join-Path $PSHOME 'pwsh.exe') -NoProfile -File (Join-Path $PSScriptRoot 'test-backup.ps1') @opts
        if ($LASTEXITCODE) { throw "$id simulated menu checks failed." }
    }
} finally {
    foreach ($file in @($target,$backup,$other,$mw)) { [IO.File]::Delete($file) }
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($work) }
    catch { Write-Verbose "Loaded test build retained until process exit at $tool" }
}
