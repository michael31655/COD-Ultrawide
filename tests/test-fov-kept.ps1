param([Parameter(Mandatory)][ValidateSet('Ghosts','AW')][string]$Game, [Parameter(Mandatory)][string]$Work, [string]$Bin, [string]$Common = 'R:\SteamLibrary\steamapps\common')
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\window.ps1"
. "$PSScriptRoot\originals.ps1"
if (!$Bin) { $Bin = Join-Path (Split-Path $PSScriptRoot) 'bin' }
if (Test-Path -LiteralPath $Work) { throw 'Use a new work folder.' }
[void][IO.Directory]::CreateDirectory($Work); $Work = (Resolve-Path -LiteralPath $Work).ProviderPath
$script:count = 0; $script:fail = 0
function Check([string]$Name, $Ok) { $script:count++; if (!$Ok) { $script:fail++; "FAIL $Game $Name" } else { "PASS $Game $Name" } }
$installer = "$Work\$Game-Ultrawide-patcher.exe"; Copy-Item -LiteralPath "$Bin\$Game\$Game-Ultrawide-patcher.exe" -Destination $installer
$assembly = [Reflection.Assembly]::LoadFile($installer)
$assembly.GetType('Running').GetField('Named', $windowFlags).SetValue($null, [Func[string, bool]] { param($n) $false })
foreach ($pair in $files[$Game]) { $p = $pair.Split('|'); Copy-Item -LiteralPath (Join-Path $Common $p[0]) -Destination (Join-Path $Work $p[1]) }
$note = "$Work\COD-Ultrawide-FOV-$(@{ Ghosts = '2013'; AW = '2014' }[$Game]).txt"; $mod = "$Work\hid.dll"; $form = $null
$tag = @{ Ghosts = 'COD-ULTRAWIDE-GHOSTS-MOVIES'; AW = 'COD-ULTRAWIDE-AW' }[$Game]
$room = @{ Ghosts = 28; AW = 20 }[$Game]
function Part([string]$Name) { Get-Part $form $Name }
function Open { if ($script:form) { $script:form.Dispose() }; $script:form = New-InstallerWindow $assembly; [OffScreen]::Show($script:form) }
function Slider { $f = Part fov; $f.GetType().GetProperty('Value', $windowFlags) }
function Slid { (Slider).GetValue((Part fov), $null) }
function Slide([int]$To) { (Slider).SetValue((Part fov), $To, $null) }
function InMod { $b = [IO.File]::ReadAllBytes($mod); $i = [Text.Encoding]::GetEncoding(28591).GetString($b).IndexOf($tag, [StringComparison]::Ordinal); [BitConverter]::ToSingle($b, $i + $room + 4) }
function Say([string]$Text) { [IO.File]::WriteAllText($note, $Text) }

Open
Check "starts at the game's 65" ((Slid) -eq 65)
(Part apply).PerformClick()
Check 'installed without a number' ((Test-Path $mod) -and (InMod) -eq 0)
Say '90'; Open
Check 'a choice made only in the game is shown' ((Slid) -eq 90)
(Part list).SelectedIndex = 0; (Part apply).PerformClick()
Check 'changing the ratio keeps it' ((InMod) -eq 90 -and !(Test-Path $note) -and (Slid) -eq 90)
Say '75'; Open; Slide 100; (Part apply).PerformClick()
Check 'the slider wins over an older choice' ((InMod) -eq 100 -and !(Test-Path $note) -and (Slid) -eq 100)
Say '65'; Open
Check "the game's own number, chosen in the game, is shown" ((Slid) -eq 65)
(Part list).SelectedIndex = 1; (Part apply).PerformClick(); Open
Check 'and stays after a change of the ratio' ((Slid) -eq 65)
Say '80'; Open; (Part restore).PerformClick()
Check 'removing the mod keeps the number for next time' (!(Test-Path $mod) -and [IO.File]::ReadAllText($note) -eq '80')
Open
Check 'the next install offers it' ((Slid) -eq 80)
Slide 65; (Part apply).PerformClick(); Open
Check "going back to the game's 65 wins over the kept number" ((Slid) -eq 65 -and !(Test-Path $note))
foreach ($bad in '64', '200', 'x', '') { Say $bad; Open; Check "a note with '$bad' is ignored" ((Slid) -eq 65) }
$form.Dispose()
"$script:count checks, $script:fail failed"
