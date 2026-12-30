param([switch]$Hook)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

if ($Hook) {
    if ([Console]::IsInputRedirected) {
        $sent = [Console]::In.ReadToEnd()
        if ($sent) {
            try { if (($sent | ConvertFrom-Json).stop_hook_active) { exit 0 } } catch { }
        }
    }
}

$problems = New-Object System.Collections.Generic.List[string]
$games = 'COD1', 'UO', 'COD2', 'COD4', 'WaW', 'MW2', 'BO1', 'MW3', 'BO2', 'Ghosts', 'AW', 'BO3', 'IW'

function Get-Text($path) { [IO.File]::ReadAllText($path, [Text.Encoding]::UTF8) }
function Get-Part($path) { $path.Substring($root.Length + 1).Replace('\', '/') }
function Get-Short($path) { (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.Substring(0, 8) }

$limits = @{
    'AGENTS.md' = 8; 'CLAUDE.md' = 1; 'docs/TODO.md' = 8; 'docs/CUTSCENES.md' = 8; 'docs/FOV.md' = 8; 'docs/BORDERLESS.md' = 8
    'docs/SHARED-CODE.md' = 14; 'docs/BO3.md' = 31; 'docs/BO2.md' = 16; 'docs/BO1.md' = 16; 'docs/COD1.md' = 17; 'docs/AW.md' = 18
}
$docs = New-Object System.Collections.Generic.List[string]
foreach ($name in 'AGENTS.md', 'CLAUDE.md', 'README.md', 'private-notes/README.md') {
    $path = Join-Path $root $name
    if (Test-Path -LiteralPath $path) { $docs.Add($path) }
}
Get-ChildItem -LiteralPath (Join-Path $root 'docs') -Filter *.md | ForEach-Object { $docs.Add($_.FullName) }
Get-ChildItem -LiteralPath (Join-Path $root 'games') -Directory | ForEach-Object {
    $path = Join-Path $_.FullName 'README.md'
    if (Test-Path -LiteralPath $path) { $docs.Add($path) }
}

foreach ($id in $games) {
    if (-not (Test-Path -LiteralPath (Join-Path $root "docs/$id.md"))) { $problems.Add("docs/$id.md is missing") }
}

$private = Test-Path -LiteralPath (Join-Path $root 'private-notes')
$folders = 'docs|shared|tests|games|private-notes|experiments|save-points|\.github|\.claude'
foreach ($path in $docs) {
    $name = Get-Part $path
    $text = Get-Text $path
    if ($name -ne 'README.md') {
        $limit = 14
        if ($limits.ContainsKey($name)) { $limit = $limits[$name] }
        $size = (Get-Item -LiteralPath $path).Length
        if ($size -gt $limit * 1024) { $problems.Add("$name has $size bytes, its limit is $($limit * 1024). Cut history, not learnings") }
    }
    $here = Split-Path -Parent $path
    foreach ($m in [regex]::Matches($text, '\]\(([^)\s]+)\)')) {
        $link = $m.Groups[1].Value
        if ($link -match '^[a-z]+:' -or $link.StartsWith('#')) { continue }
        $file = [Uri]::UnescapeDataString(($link -split '#')[0])
        if (-not (Test-Path -LiteralPath (Join-Path $here $file))) { $problems.Add("${name}: link to $link leads nowhere") }
    }
    foreach ($m in [regex]::Matches($text, '`((?:' + $folders + ')/[^`\s]*)`')) {
        $file = $m.Groups[1].Value
        if ($file -match '[<>*{}|]|\.\.\.') { continue }
        if (-not $private -and $file -match '^(private-notes|save-points|experiments|\.claude|tests/test-save-points)|/archive') { continue }
        if (-not (Test-Path -LiteralPath (Join-Path $root $file))) { $problems.Add("${name}: $file does not exist") }
    }
}

$state = @{}
$hashes = @{}
$todo = Join-Path $root 'docs/TODO.md'
if (Test-Path -LiteralPath $todo) {
    foreach ($line in (Get-Text $todo) -split "`n") {
        $m = [regex]::Match($line, '^\| (\w+) \| ([\d.]+) `([0-9A-F]{8})` \| ([\d.]+) `([0-9A-F]{8})`')
        if ($m.Success) {
            $state[$m.Groups[1].Value] = @{ Public = $m.Groups[3].Value; Number = $m.Groups[4].Value; Newest = $m.Groups[5].Value }
            $hashes[$m.Groups[3].Value] = 1
            $hashes[$m.Groups[5].Value] = 1
        }
    }
    foreach ($id in $games) {
        if (-not $state.ContainsKey($id)) { $problems.Add("docs/TODO.md: no readable row for $id in the State table"); continue }
        $row = $state[$id]
        $public = Join-Path $root "games/$id/$id-Ultrawide-patcher.exe"
        if ((Test-Path -LiteralPath $public) -and (Get-Short $public) -ne $row.Public) { $problems.Add("docs/TODO.md: public hash of $id is $(Get-Short $public) in games/$id") }
        $newest = Join-Path $root "bin/$id/$id-Ultrawide-patcher.exe"
        if ((Test-Path -LiteralPath $newest) -and (Get-Short $newest) -ne $row.Newest) { $problems.Add("docs/TODO.md: newest hash of $id is $(Get-Short $newest) in bin/$id") }
        $source = Join-Path $root "games/$id/$id-Ultrawide.cs"
        if (Test-Path -LiteralPath $source) {
            $m = [regex]::Match((Get-Text $source), 'AssemblyVersion\("([\d.]+)"\)')
            if ($m.Success -and $m.Groups[1].Value -notmatch ('^' + [regex]::Escape($row.Number) + '(\.0)*$')) { $problems.Add("docs/TODO.md: $id says $($row.Number), its source says $($m.Groups[1].Value)") }
        }
    }
}
$sums = Join-Path $root 'docs/CHECKSUMS.md'
if (Test-Path -LiteralPath $sums) {
    foreach ($m in [regex]::Matches((Get-Text $sums), '`(\w+)-Ultrawide-patcher[-.0-9]*exe` \| `(\w{64})`')) {
        $id = $m.Groups[1].Value
        if ($state.ContainsKey($id) -and $m.Groups[2].Value.Substring(0, 8) -ne $state[$id].Public) { $problems.Add("docs/CHECKSUMS.md: $id differs from docs/TODO.md") }
    }
}
foreach ($path in $docs) {
    $name = Get-Part $path
    if ($name -in 'docs/TODO.md', 'docs/CHECKSUMS.md') { continue }
    $text = Get-Text $path
    foreach ($hash in $hashes.Keys) {
        if ($text.Contains($hash)) { $problems.Add("${name}: holds the build hash $hash, which belongs only in docs/TODO.md") }
    }
}

$cLike = New-Object Text.RegularExpressions.Regex('@"(?:""|[^"])*"|r(#+)".*?"\1|"(?:\\.|[^"\\\n])*"|''(?:\\.[^''\n]*|[^''\\\n])''|(?<c>//[^\n]*|/\*.*?\*/)', 'Singleline, Compiled')
$hashLike = New-Object Text.RegularExpressions.Regex('""".*?"""|''''''.*?''''''|"(?:\\.|[^"\\\n])*"|''(?:\\.|[^''\\\n])*''|(?<=^|\s)(?<c>#[^\n]*)', 'Singleline, Compiled, Multiline')
$shell = New-Object Text.RegularExpressions.Regex('"(?:\\.|[^"\\])*"|''[^'']*''|(?<=^|\s)(?<c>#[^\n]*)', 'Singleline, Compiled, Multiline')
$sources = New-Object System.Collections.Generic.List[object]
foreach ($folder in 'shared', 'tests', 'games', 'save-points', 'experiments', '.github', '.claude') {
    $path = Join-Path $root $folder
    if (Test-Path -LiteralPath $path) { Get-ChildItem -LiteralPath $path -Recurse -File -Force | ForEach-Object { $sources.Add($_) } }
}
Get-ChildItem -LiteralPath $root -Filter *.ps1 -File | ForEach-Object { $sources.Add($_) }
foreach ($file in $sources) {
    $name = Get-Part $file.FullName
    if ($name -match '(^|/)(archive|bin|obj|base|__pycache__|kept)/|^experiments/fov-installer/') { continue }
    $found = $null
    switch -Regex ($file.Extension) {
        '^\.(cs|rs|c|h)$' { $found = @($cLike.Matches((Get-Text $file.FullName)) | Where-Object { $_.Groups['c'].Success } | ForEach-Object { $_.Groups['c'] }) }
        '^\.(py)$' { $found = @($hashLike.Matches((Get-Text $file.FullName)) | Where-Object { $_.Groups['c'].Success -and $_.Value -notmatch '^#!' } | ForEach-Object { $_.Groups['c'] }) }
        '^\.(sh|yml)$' { $found = @($shell.Matches((Get-Text $file.FullName)) | Where-Object { $_.Groups['c'].Success -and $_.Value -notmatch '^#!' } | ForEach-Object { $_.Groups['c'] }) }
        '^\.ps1$' {
            $tokens = $null; $errors = $null
            [void][System.Management.Automation.Language.Parser]::ParseFile($file.FullName, [ref]$tokens, [ref]$errors)
            $found = @($tokens | Where-Object { $_.Kind -eq 'Comment' -and $_.Text -notmatch '^#requires' })
        }
    }
    if ($found) {
        $first = "$(if ($found[0].Extent) { $found[0].Extent.Text } else { $found[0].Value })".Trim()
        if ($first -match '(?i)copyright|license') { continue }
        $problems.Add("${name}: $($found.Count) code comment(s), first: $($first.Substring(0, [Math]::Min(60, $first.Length)))")
    }
}

if ($problems.Count) {
    $report = "check-docs: $($problems.Count) problem(s)`n" + (($problems | ForEach-Object { "- $_" }) -join "`n")
    if ($Hook) {
        [Console]::Error.WriteLine("$report`nFix what your own work caused. Name the rest in your report, do not fix it silently.")
        exit 2
    }
    Write-Host $report
    exit 1
}
if (-not $Hook) { Write-Host "check-docs: $($docs.Count) pages, $($state.Count) games, no problems" }
exit 0
