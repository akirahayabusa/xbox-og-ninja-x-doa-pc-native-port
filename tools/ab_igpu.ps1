# Before / after performance on the integrated GPU (the iron rule: nothing added may slow the game; docs/33 stage 0).
# Black's attract demo (-BlackSeconds) and Ninja Gaiden 2004's opening (-Ng04Seconds), old and new alternated -Runs times,
# each from an empty shader cache and its own copy of the hard disk, recorded with --perf-at; tools\perf_sum.py sums up.
#   -Old / -New: folders holding hayabusa.dll (blackrt.dll before 2026-12-11) (and the game programs if they changed; else -Bin's are used)
#   -Games: the folder holding x21\ and ng04\ (the player's own unpacked games, never in the repository)
#   -BlackHdd / -Ng04Hdd: hard disk folders to copy for each run (none: an empty one)
#   -Scale / -Aniso: the picture quality (default high: x4 on the integrated GPU, x8 on the dedicated one, -Gpu 2; 16)
# Check first that no remote-control program (AweSun) is capturing the screen: it slows the desktop and fakes the
# numbers; its CPU time is printed before and after.
#   tools\ab_igpu.ps1 -Old <dir> -New <dir> -Bin <dir> -Games <dir> -Out <dir> [-Runs 2] [-Ng04Hdd <hdd>]
param([Parameter(Mandatory = $true)][string]$Old, [Parameter(Mandatory = $true)][string]$New, [Parameter(Mandatory = $true)][string]$Bin,
      [Parameter(Mandatory = $true)][string]$Games, [Parameter(Mandatory = $true)][string]$Out, [int]$Runs = 2,
      [int]$BlackSeconds = 160, [int]$Ng04Seconds = 44, [string]$BlackHdd, [string]$Ng04Hdd, [int]$Gpu = 1, [double]$Scale = 0, [int]$Aniso = 16)
$ErrorActionPreference = 'Stop'
# The picture quality speed is measured at: high, where a change that costs the GPU shows (the default x3 hides it)
if (-not $Scale) { $Scale = if ($Gpu -eq 2) { 8 } else { 4 } }
$root = Split-Path -Parent $PSScriptRoot
$prefs = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path -LiteralPath $Out).Path
# the games run from another folder: every path made absolute here
$Old, $New, $Bin, $Games = @($Old, $New, $Bin, $Games) | ForEach-Object { (Resolve-Path -LiteralPath $_).Path }
if ($BlackHdd) { $BlackHdd = (Resolve-Path -LiteralPath $BlackHdd).Path }
if ($Ng04Hdd) { $Ng04Hdd = (Resolve-Path -LiteralPath $Ng04Hdd).Path }
function Remote-Cpu { (@(Get-Process | Where-Object { $_.ProcessName -match 'AweSun|SunloginClient|TeamViewer|ToDesk' } | ForEach-Object { [math]::Round($_.CPU, 1) }) -join '/') }

# The runtime beside a build's programs: hayabusa.dll, or blackrt.dll in builds before 2026-12-11
function Get-Runtime($dir) {
    foreach ($n in 'hayabusa.dll', 'blackrt.dll') { if (Test-Path -LiteralPath "$dir\$n") { return "$dir\$n" } }
    throw "no runtime (hayabusa.dll or blackrt.dll) in $dir"
}

function Run-One($tag, $side, $exeName, $xbe, $hdd, $sec) {
    $w = "$Out\_bin"
    Remove-Item -Recurse -Force -LiteralPath $w -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $w | Out-Null
    $exeSrc = if (Test-Path -LiteralPath "$side\$exeName") { "$side\$exeName" } else { "$Bin\$exeName" }
    Copy-Item -LiteralPath $exeSrc, (Get-Runtime $side) $w
    # each side's own seed files, laid out as its package has them: seed\<game>\ (project\docs\35 section 5d), or beside
    # the programs (3.0.0 and before); the repository's seed\ only for a side with neither (a bare build folder)
    $oldSeed = @('draw_states.bin', 'shader_seed.bin', 'texture_pool.txt', 'vertex_programs.bin', 'cpu_textures.bin') |
        ForEach-Object { "$side\$_" } | Where-Object { Test-Path -LiteralPath $_ }
    if (Test-Path -LiteralPath "$side\seed") { Copy-Item -Recurse -LiteralPath "$side\seed" "$w\seed" }
    elseif ($oldSeed) { Copy-Item -LiteralPath $oldSeed $w }
    else { Copy-Item -Recurse -LiteralPath "$root\seed" "$w\seed" }
    $exe = "$w\$exeName"
    $o = "$Out\$tag"
    Remove-Item -Recurse -Force -LiteralPath $o -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $o | Out-Null
    if ($hdd) { Copy-Item -Recurse -LiteralPath $hdd "$o\hdd" } else { New-Item -ItemType Directory -Force "$o\hdd" | Out-Null }
    Set-ItemProperty $prefs -Name $exe -Value "GpuPreference=$Gpu;"
    try {
        $p = Start-Process -FilePath $exe -WorkingDirectory $w -PassThru -ArgumentList @(
            "`"$xbe`"", '--hdd', "`"$o\hdd`"", '--log', "`"$o\run.log`"", '--background', '--window', '1280x720', '--scale', $Scale, '--aniso', $Aniso, '--timeout', $sec,
            '--shot-every', '100000000', '--hitch-detail', '--perf-at', "3:$($sec - 10)")
        if (-not $p.WaitForExit(($sec + 130) * 1000)) { Stop-Process -Id $p.Id -Force; Write-Warning "$tag did not end" }
    } finally { Remove-ItemProperty $prefs -Name $exe -ErrorAction SilentlyContinue }
    $rec = Get-ChildItem "$w\perf" -Directory -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($rec) { Move-Item -LiteralPath $rec.FullName "$o\perf" }
    Remove-Item -Recurse -Force -LiteralPath "$o\hdd", $w
    "$tag done (exit $($p.ExitCode))"
}

"started $(Get-Date); remote-control CPU s: $(Remote-Cpu)"
foreach ($r in 1..$Runs) {
    # the order turned round every other round: the first of a pair can be slower whatever it is (0.3 ms in DOA2, 1.2.2)
    $sides = @(@('old', $Old), @('new', $New)); if ($r % 2 -eq 0) { [array]::Reverse($sides) }
    foreach ($s in $sides) { Run-One "black_$($s[0])_r$r" $s[1] 'Ninja Gaiden Black.exe' "$Games\x21\default.xbe" $BlackHdd $BlackSeconds }
    foreach ($s in $sides) { Run-One "ng04_$($s[0])_r$r" $s[1] 'Ninja Gaiden.exe' "$Games\ng04\default.xbe" $Ng04Hdd $Ng04Seconds }
}
"done $(Get-Date); remote-control CPU s: $(Remote-Cpu) (a rise of more than a few seconds: it was capturing, the numbers are not good)"
& python -I "$root\tools\perf_sum.py" $Out
