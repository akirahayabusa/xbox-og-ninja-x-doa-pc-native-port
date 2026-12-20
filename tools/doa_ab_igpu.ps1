# Dead or Alive's and Tenchu 3's before / after performance on the integrated GPU (the iron rule: nothing added may slow a game), as
# tools\ab_igpu.ps1 does for Ninja Gaiden: each game from the title into a fight by keys (doa-native's tools/first_play_ab.sh),
# old and new alternated -Runs times, each from an empty shader cache and its own copy of the hard disk, with each side's own
# seed as its package lays it out (seed\<game>\, or the files beside the programs in 1.x); recorded with --perf-at.
# tools\doa_perf_sum.py sums up: frame times, hitches, the first scene's cost.
#   -Old / -New: folders holding the Dead or Alive programs and hayabusa.dll (and their seed)
#   -Games: the folder or folders holding dou\, doa3\, doax\, tenchu3\disc_us\ (the player's own unpacked games, never in the repository)
#   -Doa2Hdd: DOA2's hard disk with its title's files installed (its cache partition; none: DOA2 installs first, ~1 min)
#   -Scale / -Aniso: the picture quality (default high: x4 on the integrated GPU, x8 on the dedicated one, -Gpu 2; 16)
# Check first that no remote-control program (AweSun) is capturing the screen: its CPU time is printed before and after.
#   tools\doa_ab_igpu.ps1 -Old <dir> -New <dir> -Games <dir> -Out <dir> [-Runs 2] [-Doa2Hdd <hdd>] [-Only doa2,doa3]
param([Parameter(Mandatory = $true)][string]$Old, [Parameter(Mandatory = $true)][string]$New,
      [Parameter(Mandatory = $true)][string[]]$Games, [Parameter(Mandatory = $true)][string]$Out, [int]$Runs = 2,
      [string]$Doa2Hdd, [string[]]$Only, [int]$Gpu = 1, [double]$Scale = 0, [int]$Aniso = 16)
$ErrorActionPreference = 'Stop'
# The picture quality speed is measured at: high, where a change that costs the GPU shows (the default x3 hides it)
if (-not $Scale) { $Scale = if ($Gpu -eq 2) { 8 } else { 4 } }
$root = Split-Path -Parent $PSScriptRoot
$prefs = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path -LiteralPath $Out).Path
$Old, $New = @($Old, $New) | ForEach-Object { (Resolve-Path -LiteralPath $_).Path }
$Games = @($Games | ForEach-Object { $_ -split ',' } | Where-Object { $_ } | ForEach-Object { (Resolve-Path -LiteralPath $_).Path })
if ($Doa2Hdd) { $Doa2Hdd = (Resolve-Path -LiteralPath $Doa2Hdd).Path }
# -Only a,b through powershell -File arrives as one string "a,b": split it here
if ($Only) { $Only = @($Only | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ }) }
function Remote-Cpu { (@(Get-Process | Where-Object { $_.ProcessName -match 'AweSun|SunloginClient|TeamViewer|ToDesk' } | ForEach-Object { [math]::Round($_.CPU, 1) }) -join '/') }

# fight keys from second $a to $b: throw, walk in, punch (first_play_ab.sh's m())
function Fight($a, $b) { $s = ''; for ($t = $a; $t -lt $b; $t += 3) { $s += ",${t}s:x*130,$($t + 1)s:right*400,$($t + 2)s:a*130" }; $s }
$jobs = @(
    @{ n = 'doa2'; exe = 'Dead or Alive 2 Ultimate.exe'; xbe = 'dou\default.xbe'; hdd = $Doa2Hdd; end = 115; at = '20:92'
       keys = '32s:start*130,35s:start*130,38s:start*130,41s:a*130,44s:a*130,47s:a*130,50s:a*130,53s:a*130' + (Fight 57 112) },
    @{ n = 'doa3'; exe = 'Dead or Alive 3.exe'; xbe = 'doa3\default.xbe'; end = 115; at = '20:92'
       keys = '42s:start*130,46s:start*130,50s:start*130,53s:a*130,56s:a*130,59s:a*130' + (Fight 63 112) },
    @{ n = 'doa1'; exe = 'Dead or Alive 1 Ultimate.exe'; xbe = 'dou\Doa1.xbe'; end = 85; at = '4:78'
       keys = '14s:start*130,18s:start*130,22s:a*130,26s:a*130,30s:a*130' + (Fight 34 82) },
    @{ n = 'doax'; exe = 'Dead or Alive Xtreme Beach Volleyball.exe'; xbe = 'doax\default.xbe'; end = 115; at = '20:92'
       keys = '40s:start*130,45s:start*130,49s:start*130,52s:down*130,55s:a*130,58s:a*130' + (Fight 61 112) },
    # its first mission's opening and start: the same scenes every run
    @{ n = 'tenchu'; exe = 'Tenchu Return from Darkness.exe'; xbe = 'tenchu3\disc_us\default.xbe'; end = 205; at = '160:40'
       keys = '14s:start,18s:start,22s:a,28s:start,34s:a,40s:a,46s:a,54s:a,62s:a,70s:a,78s:start,86s:a,94s:a,104s:a,114s:a,124s:a,142s:a,162s:a,182s:a' })
if ($Only) { $jobs = @($jobs | Where-Object { $Only -contains $_.n }) }
foreach ($j in $jobs) {
    $x = $Games | ForEach-Object { Join-Path $_ $j.xbe } | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if (-not $x) { throw "$($j.n): no $($j.xbe) in $($Games -join ' or ') (-Only leaves games out)" }
    $j.xbe = $x
}

function Run-One($tag, $side, $j) {
    $w = "$Out\_bin"
    Remove-Item -Recurse -Force -LiteralPath $w -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $w | Out-Null
    Copy-Item -LiteralPath "$side\$($j.exe)", "$side\hayabusa.dll" $w
    # the side's own seed, laid out as its package has it: seed\<game>\ (project\docs\35 section 5d), or beside the programs (1.x)
    $oldSeed = @('draw_states.bin', 'shader_seed.bin', 'texture_pool.txt', 'vertex_programs.bin') |
        ForEach-Object { "$side\$_" } | Where-Object { Test-Path -LiteralPath $_ }
    if (Test-Path -LiteralPath "$side\seed") { Copy-Item -Recurse -LiteralPath "$side\seed" "$w\seed" }
    elseif ($oldSeed) { Copy-Item -LiteralPath $oldSeed $w }
    else { throw "$side has no seed (seed\ or the 1.x files beside the programs)" }
    $exe = "$w\$($j.exe)"
    $o = "$Out\$tag"
    Remove-Item -Recurse -Force -LiteralPath $o -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $o | Out-Null
    # robocopy keeps the creation times DOA2 checks of its installed files
    if ($j.hdd) { robocopy $j.hdd "$o\hdd" /E /COPY:DAT /NFL /NDL /NJH /NJS /NP | Out-Null } else { New-Item -ItemType Directory -Force "$o\hdd" | Out-Null }
    Set-ItemProperty $prefs -Name $exe -Value "GpuPreference=$Gpu;"
    try {
        $p = Start-Process -FilePath $exe -WorkingDirectory $w -PassThru -ArgumentList @(
            "`"$($j.xbe)`"", '--hdd', "`"$o\hdd`"", '--log', "`"$o\run.log`"", '--background', '--offline', '--window', '1280x720', '--scale', $Scale, '--aniso', $Aniso,
            '--timeout', $j.end, '--shot-every', '100000000', '--hitch-detail', '--perf-at', $j.at, '--press', "`"$($j.keys)`"")
        # the game may start itself again (XLaunchNewImage: DOA2's default.xbe, a restart): wait for every process of this program
        $until = (Get-Date).AddSeconds($j.end + 130)
        $p.WaitForExit(($j.end + 130) * 1000) | Out-Null
        while ($mine = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe })) {
            if ((Get-Date) -gt $until) { $mine | Stop-Process -Force -Confirm:$false; Write-Warning "$tag did not end"; Start-Sleep 2; break }
            Start-Sleep 1
        }
    } finally { Remove-ItemProperty $prefs -Name $exe -ErrorAction SilentlyContinue }
    $rec = Get-ChildItem "$w\perf" -Directory -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($rec) { Move-Item -LiteralPath $rec.FullName "$o\perf" }
    Remove-Item -Recurse -Force -LiteralPath "$o\hdd", $w
    "$tag done (exit $($p.ExitCode))"
}

"started $(Get-Date); remote-control CPU s: $(Remote-Cpu)"
foreach ($r in 1..$Runs) {
    foreach ($j in $jobs) {
        # the order turned round every other round: the first of a pair can be slower whatever it is (0.3 ms in DOA2, 1.2.2)
        $sides = @(@('old', $Old), @('new', $New)); if ($r % 2 -eq 0) { [array]::Reverse($sides) }
        foreach ($s in $sides) { Run-One "$($j.n)_$($s[0])_r$r" $s[1] $j }
    }
}
"done $(Get-Date); remote-control CPU s: $(Remote-Cpu) (a rise of more than a few seconds: it was capturing, the numbers are not good)"
& python -I "$root\tools\doa_perf_sum.py" $Out
