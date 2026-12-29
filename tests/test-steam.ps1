param(
    [Parameter(Mandatory)][ValidateSet('WaW','COD4','BO2','Ghosts')][string]$Game,
    [Parameter(Mandatory)][string]$OriginalFile,
    [switch]$UseRelease
)
$ErrorActionPreference = 'Stop'
switch ($Game) {
    'Ghosts' {
        $file = 'iw6sp64_ship.exe'
        $decoys = @('iw6mp64_ship.exe','iw6sp.exe')
        $offset = 0x6C27C0
        $stock = 'E9F62F2B780D2DCE8180F4B5FD9F0022E10C9F2596CC8066128C21169B74F110'
        $wide = 'FCA02545D2A117ECF61C7AFA475363299805A01DD0BB2F162F40E354A07E308B'
    }
    'WaW' {
        $file = 'CoDWaW.exe'
        $decoys = @('CoDWaWmp.exe','iw3sp.exe')
        $offset = 0x4AFAC0
        $stock = '732900D158982C33E3121F0B86D22230BE79839BBCBFE3BDFC1238F408A7D64D'
        $wide = 'BFA44D0497DC5BAD57C86693B07B93A0CCAC15BD085F0DC3CC136DC6E2548B91'
    }
    'COD4' {
        $file = 'iw3sp.exe'
        $decoys = @('iw3mp.exe','CoDWaW.exe')
        $offset = 0x2C7E14
        $stock = '7AEC4E2E3FA9ED188809D09FC08149C9024F6208E2F296149FFD0FC90757A2ED'
        $wide = 'FE6189F88B50B67778C8DB5164962660ECC74E2DFB5636BF0F718D4DF7325005'
    }
    'BO2' {
        $file = 't6sp.exe'
        $decoys = @('t6mp.exe','t6zm.exe')
        $offset = 0x724C60
        $stock = '6ECB35C2EBA856A63F70F2DB110A42F0BCCAF3B87A7A5FFF6AC39628321B9858'
        $wide = '5FF916B773EA91255ADD2D21B0F9BCB2A69A8219DD7D6C2B8B331FD96818D291'
    }
}
function Assert-Check($condition,$label) {
    if (!$condition) { throw "Failed $label" }
    "PASS $label"
}
function Get-Hash([byte[]]$data) { [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($data)).Replace('-', '') }
function Get-State { $detect.Invoke($null,$null) }
function Set-Preset([int]$from,[int]$to) { $change.Invoke($null,[object[]]@($from,$to)) }
function Confirm-Blocked([scriptblock]$action,$label) {
    $before = if (Test-Path -LiteralPath $target) { (Get-FileHash -LiteralPath $target).Hash }
    try { & $action | Out-Null }
    catch {
        if ($_.Exception.GetBaseException() -isnot [IO.IOException]) { throw }
        $after = if (Test-Path -LiteralPath $target) { (Get-FileHash -LiteralPath $target).Hash }
        Assert-Check ($before -eq $after) "blocked $label without changing target"
        return
    }
    throw "Expected refusal for $label"
}
$inputPath = (Get-Item -LiteralPath $OriginalFile).FullName
$bytes = [IO.File]::ReadAllBytes($inputPath)
Assert-Check ((Get-Hash $bytes) -eq $stock) 'reference SHA-256'
Assert-Check ([BitConverter]::ToSingle($bytes,$offset) -eq [single](16/9)) '16:9 at expected offset'
. (Join-Path $PSScriptRoot 'paths.ps1')
$source = Get-PatcherPath $Game -UseRelease:$UseRelease
$toolName = Split-Path $source -Leaf
$dir = [IO.Directory]::CreateDirectory((Join-Path ([IO.Path]::GetTempPath()) ('cod-file-' + [guid]::NewGuid().ToString('N')))).FullName
$tool = Join-Path $dir $toolName
$target = Join-Path $dir $file
$backup = $target + '.bak'
try {
    Copy-Item -LiteralPath $source -Destination $tool
    $asm = [Reflection.Assembly]::LoadFrom($tool)
    if ($asm.Location -ne $tool) { throw 'Run the test in a fresh PowerShell process.' }
    $type = $asm.GetType('Game',$true)
    $detect = $type.GetMethod('Detect',[Reflection.BindingFlags]'Static,NonPublic')
    $change = $type.GetMethod('Change',[Reflection.BindingFlags]'Static,NonPublic')
    foreach ($alt in $decoys) { [IO.File]::WriteAllBytes((Join-Path $dir $alt),$bytes) }
    Confirm-Blocked { Get-State } 'missing sibling'
    if ($Game -eq 'Ghosts') {
        $preferred = $type.GetMethod('Preferred',[Reflection.BindingFlags]'Static,NonPublic')
        Assert-Check ($preferred.Invoke($null,$null) -eq 4) 'default to 32:9'
        [IO.File]::WriteAllBytes($target,[byte[]](0x4D,0x5A))
        Confirm-Blocked { Get-State } 'incomplete executable'
        $changed = $bytes.Clone()
        [BitConverter]::GetBytes([single]1.9).CopyTo($changed,$offset)
        [IO.File]::WriteAllBytes($target,$changed)
        Confirm-Blocked { Get-State } 'unrecognized ratio'
        Assert-Check (!(Test-Path -LiteralPath $backup)) 'rejected inputs leave no backup'
    }
    $changed = $bytes.Clone()
    $changed[100] = $changed[100] -bxor 1
    [IO.File]::WriteAllBytes($target,$changed)
    Confirm-Blocked { Get-State } 'same-size modification'
    if ($Game -in 'COD4','WaW') {
        $padded = [byte[]]::new($changed.Length + 1)
        $changed.CopyTo($padded,0)
        [IO.File]::WriteAllBytes($target,$padded)
        Confirm-Blocked { Get-State } 'modified Steam file with an extra byte'
        Assert-Check (!(Test-Path -LiteralPath $backup)) 'rejected padded game creates no backup'
    }
    [IO.File]::WriteAllBytes($target,$bytes)
    Assert-Check (((Get-State) -eq -1) -and !(Test-Path -LiteralPath $backup) -and
        (Get-FileHash -LiteralPath $target).Hash -eq $stock) 'stock detection without writes'
    $library = Join-Path $dir 'faultrep.dll'
    if ($Game -eq 'WaW') {
        [IO.File]::WriteAllBytes($library,[byte[]](1,2,3))
        Confirm-Blocked { Set-Preset -1 4 } 'another mod using faultrep.dll'
        Assert-Check ((Get-Item -LiteralPath $library).Length -eq 3) 'other faultrep.dll preserved'
        [IO.File]::Delete($library)
        $reshade = Join-Path $dir 'd3d9.dll'
        [IO.File]::WriteAllBytes($reshade,[byte[]](4,5,6))
        foreach ($i in 0..4) {
            Set-Preset ($i-1) $i
            $data = [IO.File]::ReadAllBytes($library)
            $at = [Text.Encoding]::GetEncoding(28591).GetString($data).IndexOf("COD-ULTRAWIDE-WAW`0") + 20
            $want = [single]@((2560/1080),(3440/1440),(3840/1600),(3840/1200),(5120/1440))[$i]
            Assert-Check (((Get-State) -eq $i) -and [BitConverter]::ToSingle($data,$at) -eq $want -and
                (Get-FileHash -LiteralPath $target).Hash -eq $stock -and !(Test-Path -LiteralPath $backup)) "preset $i in mod file with original EXE"
        }
        Set-Preset 4 -1
        Assert-Check (!(Test-Path -LiteralPath $library) -and (Get-State) -eq -1 -and
            !(Test-Path -LiteralPath $backup)) 'remove deletes the mod file and leaves nothing behind'
        Assert-Check ([BitConverter]::ToString([IO.File]::ReadAllBytes($reshade)) -eq '04-05-06') 'ReShade d3d9.dll untouched'
        [IO.File]::Delete($reshade)
    }
    $ratios = @((2560/1080),(3440/1440),(3840/1600),(3840/1200),(5120/1440))
    foreach ($i in 0..4) {
        $expected = $bytes.Clone()
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected,$offset)
        if ($Game -eq 'Ghosts' -and !$UseRelease) { [BitConverter]::GetBytes([uint64]2097152).CopyTo($expected,0x1D0) }
        if ($Game -eq 'COD4') { $expected[0x10E] = $expected[0x10E] -bor 0x20 }
        if ($Game -eq 'WaW') {
            [IO.File]::WriteAllBytes($target,$expected)
            [IO.File]::WriteAllBytes($backup,$bytes)
        } else { Set-Preset ($i-1) $i }
        Assert-Check (((Get-State) -eq $i) -and (Get-FileHash -LiteralPath $target).Hash -eq (Get-Hash $expected) -and
            (Get-FileHash -LiteralPath $backup).Hash -eq $stock) "preset $i exact bytes and backup"
    }
    $plain = [IO.File]::ReadAllBytes($target)
    if ($Game -eq 'Ghosts') { [BitConverter]::GetBytes([uint64]755360).CopyTo($plain,0x1D0) }
    Assert-Check ((Get-Hash $plain) -eq $wide) 'independent 32:9 hash'
    $final = Get-Hash $expected
    Confirm-Blocked { Set-Preset -1 0 } 'stale menu'
    [IO.File]::Delete($backup)
    Confirm-Blocked { Set-Preset 4 -1 } 'missing backup'
    $bad = $bytes.Clone()
    $bad[100] = $bad[100] -bxor 1
    [IO.File]::WriteAllBytes($backup,$bad)
    Confirm-Blocked { Set-Preset 4 -1 } 'corrupt backup'
    [IO.File]::WriteAllBytes($backup,$bytes)
    Assert-Check ((Get-State) -eq 4) 'recognize existing 32:9 patch'
    Set-Preset 4 -1
    Assert-Check (((Get-State) -eq -1) -and (Get-FileHash -LiteralPath $target).Hash -eq $stock) 'byte-identical restore'
    if ($Game -eq 'WaW') {
        [IO.File]::WriteAllBytes($target,$expected)
        [void](Get-State)
        Set-Preset 4 4
        Assert-Check ((Get-FileHash -LiteralPath $target).Hash -eq $stock -and (Test-Path -LiteralPath $library) -and
            (Get-State) -eq 4) 'apply repairs an older file edit'
        [IO.File]::Delete($library)
    } else {
        Set-Preset -1 4
        Assert-Check ((Get-FileHash -LiteralPath $target).Hash -eq $final) 'apply 32:9 directly'
    }
    $expected[100] = $expected[100] -bxor 1
    [IO.File]::WriteAllBytes($target,$expected)
    Confirm-Blocked { Set-Preset 4 -1 } 'externally changed game'
    foreach ($alt in $decoys) {
        Assert-Check ((Get-FileHash -LiteralPath (Join-Path $dir $alt)).Hash -eq $stock) "ignored $alt"
    }
    Assert-Check (!(Get-ChildItem -LiteralPath $dir -Filter '*.tmp')) 'no staging files'
    Assert-Check ((Get-FileHash -LiteralPath $inputPath).Hash -eq $stock) 'supplied file unchanged'
} finally {
    foreach ($item in @($target,$backup,(Join-Path $dir 'faultrep.dll'))) { [IO.File]::Delete($item) }
    foreach ($alt in $decoys) { [IO.File]::Delete((Join-Path $dir $alt)) }
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($dir) }
    catch { Write-Verbose "Loaded test tool retained at $tool" }
}
