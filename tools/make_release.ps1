# Packs a release of XBOX OG NINJA x DOA (project\docs\35 section 5d; the user, 2026-12-12): dist\xbox-og-ninja-x-doa-pc-
# launcher-<version>-win32.zip with one folder, XBOX-OG-NINJA-x-DOA\, holding
#   - the launcher (XBOX OG NINJA x DOA PC Launcher.exe, the way in: it installs each game from the player's own image and
#     starts it), the six game programs and hayabusa.dll;
#   - seed\<name>\ for each set of games recorded together (games/ StubProgram::seed: ninja_gaiden, dou, doa3, doax,
#     tenchu3): the
#     shaders (shader_seed.bin, tools\make_shader_seed.py), draw states (draw_states.bin, make_draw_seed.py), texture pool
#     (texture_pool.txt, make_texture_seed.py), where the game's vertex programs are in its default.xbe (vertex_programs.bin,
#     make_vsh_seed.py) and, Ninja Gaiden's, the ripple textures the game computes on the CPU (cpu_textures.bin,
#     make_cputex_seed.py): made at a first start instead of as each area first shows them. Data, no game code. Each
#     folder records the shader generator its shader_seed.bin was made with (shader_generator.txt, checked here);
#   - README.md / README.en.md (what both series share: the launcher, installing, the shared settings, online, saves),
#     README-Ninja-Gaiden(.en).md and README-DOA(.en).md (each series' own), the Chinese and English smoothness guides
#     and LICENSE.txt. The file list is checked below (2.2.37.4-2.2.37.8 shipped without the READMEs).
# The launcher's background art is inside its .exe; the programs carry their series' icon (launcher/art, launcher_doa/art,
# launcher_tenchu/art:
# the exceptions to "no game assets", README, Legal). What the programs write stays in the folder (savedata\,
# hayabusa.ini, cache\). hayabusa.pdb, hayabusa.map and the launcher's .pdb go into a separate -symbols zip, kept to read
# crash reports.
# Build first (PORT_ICON / DOA_ICON / TENCHU_ICON / LAUNCHER_ICON default to the series' and the launcher's icons):
#   cmake -S loader -B ..\build\release -A Win32
#   cmake --build ..\build\release --config RelWithDebInfo
# then: tools\make_release.ps1 -Bin ..\build\release\RelWithDebInfo -GameFolder <folder of x21\ and ng04\>
#         -Ng04UpdateHdd <hdd> -OnlineHdd <hdd> -DoaGameFolder <Dead or Alive's unpacked games>,<the folder of tenchu3\>
# (-OnlineHdd: a hard disk with the port's registered online console, for 2004's downloader runs; tools\ngb_checks.ps1)
# Every edition the port supports must be in those folders (tools\release_games.py, the first thing checked here).
# Nothing is zipped before both series' checks have passed on the package's own files: tools\ngb_checks.ps1 (the
# launcher's click areas and pages, each Ninja Gaiden program on the player's own unpacked games) and
# tools\doa_checks.ps1 (each Dead or Alive program), then tools\device_checks.py (the device reset and made anew, in play).
# -NoGames leaves the game runs out, with a warning; never for a release. The iGPU before / after comparison (tools\ab_igpu.ps1) is run by hand before this.
param([string]$Bin = '', [string]$Config = 'RelWithDebInfo', [string]$GameFolder, [string[]]$Ng04UpdateHdd,
      [string]$OnlineHdd, [string[]]$DoaGameFolder, [switch]$NoGames)
$ErrorActionPreference = 'Stop'
if (-not ($GameFolder -and $DoaGameFolder) -and -not $NoGames) {
    throw 'name the unpacked games with -GameFolder <Ninja Gaiden''s> -DoaGameFolder <Dead or Alive''s>, or say -NoGames to leave the game checks out'
}

$root = Split-Path -Parent $PSScriptRoot
# through powershell -File "a,b" arrives as one string
$DoaGameFolder = @($DoaGameFolder | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
if (-not $NoGames) {
    & python -I "$root\tools\release_games.py" $GameFolder @DoaGameFolder
    if ($LASTEXITCODE) { throw 'a supported edition has no game in -GameFolder / -DoaGameFolder: it would ship unchecked' }
}
$cmake = Get-Content "$root\loader\CMakeLists.txt" -Raw
if ($cmake -notmatch 'project\(\S+ VERSION (\d+\.\d+\.\d+(\.\d+)?)') { throw 'no project VERSION in loader\CMakeLists.txt' }
$version = $Matches[1]
if ($cmake -match 'set\(NGB_VERSION_STRING "([^"]+)"\)') {
    $version = $Matches[1] -replace '\$\{PROJECT_VERSION\}', $version
}
if (-not $Bin) { $Bin = "$root\loader\build\win32\$Config" }
$Bin = (Resolve-Path $Bin).Path
# The game programs, one per game, as the games' game.cmake declare them (ngb_game_program: a new game's is packed without a
# list here), and the launcher
$gameNames = @(Get-ChildItem "$root\loader\src\games\*\game.cmake" | ForEach-Object {
        [regex]::Matches((Get-Content -LiteralPath $_.FullName -Raw), '(?m)^\s*ngb_game_program\(\w+ \d+ "([^"]+)"') } | ForEach-Object { "$($_.Groups[1].Value).exe" })
if ($gameNames.Count -lt 7) { throw "loader\src\games: $($gameNames.Count) game programs read, 7 expected at least" }
$games = @($gameNames | ForEach-Object { "$Bin\$_" })
$launcherName = 'XBOX OG NINJA x DOA PC Launcher.exe' # shared/port_files.h kLauncherFile
$launcher = "$Bin\$launcherName"
$programs = @($launcher) + $games + @("$Bin\hayabusa.dll")
foreach ($f in $programs) { if (-not (Test-Path -LiteralPath $f)) { throw "missing ${f}: build first" } }

# The seeds: one folder per StubProgram::seed, each with its files (tenchu3 covers the start to the first mission's opening:
# later missions compile as they first show each thing)
$seedFiles = @{
    'ninja_gaiden' = @('shader_seed.bin', 'draw_states.bin', 'texture_pool.txt', 'vertex_programs.bin', 'cpu_textures.bin')
    'dou'          = @('shader_seed.bin', 'draw_states.bin', 'texture_pool.txt', 'vertex_programs.bin')
    'doa3'         = @('shader_seed.bin', 'draw_states.bin', 'texture_pool.txt', 'vertex_programs.bin')
    'doax'         = @('shader_seed.bin', 'draw_states.bin', 'texture_pool.txt', 'vertex_programs.bin')
    'tenchu3'      = @('shader_seed.bin', 'draw_states.bin', 'texture_pool.txt', 'vertex_programs.bin')
}
foreach ($d in Get-ChildItem "$root\seed" -Directory) {
    if (-not $seedFiles.ContainsKey($d.Name)) { throw "seed\$($d.Name) is not in `$seedFiles: it would not be packed" }
}
foreach ($s in $seedFiles.Keys) {
    foreach ($f in $seedFiles[$s]) {
        if (-not (Test-Path -LiteralPath "$root\seed\$s\$f")) { throw "missing seed\$s\${f}: tools\make_*_seed.py makes it" }
    }
}
# Each seed's shaders from the generator this build has (tools\shader_generator.py, project\docs\35 section 7b): a seed of
# another generator gives a player's first start nothing, silently.
& python -I "$root\tools\shader_generator.py" --check @($seedFiles.Keys | Sort-Object | ForEach-Object { "$root\seed\$_" })
if ($LASTEXITCODE -ne 0) { throw "a seed of another shader generator: make it again (tools\make_shader_seed.py)" }

# Every program carries this release's number
foreach ($f in $programs) {
    $pv = (Get-Item -LiteralPath $f).VersionInfo.ProductVersion
    if ($pv -ne $version) { throw "$f is version $pv, not ${version}: build again" }
}

# The programs' icon (icon group 1): a build made with PORT_ICON / DOA_ICON / TENCHU_ICON / LAUNCHER_ICON empty would ship
# without one
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class ReleaseRes {
  [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] public static extern IntPtr LoadLibraryExW(string f, IntPtr h, uint flags);
  [DllImport("kernel32.dll")] public static extern IntPtr FindResourceW(IntPtr m, IntPtr name, IntPtr type);
  [DllImport("kernel32.dll")] public static extern bool FreeLibrary(IntPtr m);
}
"@
foreach ($exe in @($launcher) + $games) {
    $m = [ReleaseRes]::LoadLibraryExW($exe, [IntPtr]::Zero, 0x22) # LOAD_LIBRARY_AS_DATAFILE | AS_IMAGE_RESOURCE
    if ($m -eq [IntPtr]::Zero) { throw "cannot read the resources of $exe" }
    $icon = [ReleaseRes]::FindResourceW($m, [IntPtr]1, [IntPtr]14) # RT_GROUP_ICON 1
    [ReleaseRes]::FreeLibrary($m) | Out-Null
    if ($icon -eq [IntPtr]::Zero) { throw "$exe has no icon (built with its icon empty): rebuild with the default" }
}

# Windows Defender scan of the programs: 1.1.11's launcher was a machine-learning false positive
# (Trojan:Win32/Bearfoos.A!ml) while a second build of the same source was clean. A flagged build is not shipped:
# rebuild and pack again.
$mp = "$env:ProgramFiles\Windows Defender\MpCmdRun.exe"
# Defender turned off (another antivirus, or by the user): MpCmdRun fails with "Product/Feature disabled", which is not
# a finding; the scan is skipped with a warning (scan the zip with the antivirus in use instead)
$av = Get-MpComputerStatus -ErrorAction SilentlyContinue
if ((Test-Path $mp) -and $av -and -not $av.AntivirusEnabled) {
    Write-Warning 'Windows Defender is turned off on this PC: the programs were not scanned'
} elseif (Test-Path $mp) {
    foreach ($f in $programs) {
        $r = & $mp -Scan -ScanType 3 -File $f -DisableRemediation | Out-String
        if ($r -notmatch 'found no threats') { throw "Windows Defender flags ${f}: rebuild it and pack again`n$r" }
    }
    "Windows Defender: the $($programs.Count) programs are clean"
} else { Write-Warning 'MpCmdRun.exe not found: the programs were not scanned' }

$name = "xbox-og-ninja-x-doa-pc-launcher-$version-win32"
$dist = "$root\dist"
New-Item -ItemType Directory -Force $dist | Out-Null

# Staged inside dist so nothing is written outside the project (C: is off limits).
$stage = "$dist\_stage-$PID"
$sym = "$stage-symbols"
$out = "$stage\XBOX-OG-NINJA-x-DOA"
New-Item -ItemType Directory -Force $out, $sym | Out-Null
Copy-Item -LiteralPath $programs $out
foreach ($s in $seedFiles.Keys) {
    New-Item -ItemType Directory -Force "$out\seed\$s" | Out-Null
    foreach ($f in @($seedFiles[$s]) + @('shader_generator.txt')) { Copy-Item -LiteralPath "$root\seed\$s\$f" "$out\seed\$s" }
}
$docs = 'README.md', 'README.en.md', 'README-Ninja-Gaiden.md', 'README-Ninja-Gaiden.en.md', 'README-DOA.md', 'README-DOA.en.md'
foreach ($d in $docs) { Copy-Item -LiteralPath "$root\$d" $out }
Copy-Item "$root\project\docs\18_Smoothness_Settings_CN.md" "$out\Smoothness-Settings-CN.md"
Copy-Item "$root\project\docs\18_Smoothness_Settings_EN.md" "$out\Smoothness-Settings-EN.md"
Copy-Item "$root\LICENSE" "$out\LICENSE.txt"
Copy-Item -LiteralPath "$Bin\hayabusa.pdb", "$Bin\hayabusa.map", ($launcher -replace '\.exe$', '.pdb') $sym

# The package's file list, checked: a change to the copies above (2.2.37.4 lost the READMEs that way) stops here.
$expected = @(@($launcherName) + $gameNames + @('hayabusa.dll', 'LICENSE.txt', 'Smoothness-Settings-CN.md', 'Smoothness-Settings-EN.md') +
    $docs + @($seedFiles.Keys | ForEach-Object { $s = $_; @($seedFiles[$s]) + @('shader_generator.txt') | ForEach-Object { "seed\$s\$_" } })) | Sort-Object
$staged = @(Get-ChildItem -LiteralPath $out -File -Recurse | ForEach-Object { $_.FullName.Substring($out.Length + 1) }) | Sort-Object
$diff = Compare-Object $expected $staged
if ($diff) {
    Remove-Item -Recurse -Force $stage, $sym
    throw "the package's files differ from the list: $(($diff | ForEach-Object { "$($_.SideIndicator) $($_.InputObject)" }) -join ', ')"
}

# Both series' checks, on the files about to be zipped
$check = @{ Bin = $out }
if ($GameFolder) { $check.Games = $GameFolder } # not $Games: PowerShell names are case-blind, and $games is the programs' list
if ($Ng04UpdateHdd) { $check.Ng04UpdateHdd = $Ng04UpdateHdd }
if ($OnlineHdd) { $check.OnlineHdd = $OnlineHdd }
if ($NoGames) { $check.NoGames = $true }
$doaCheck = @{ Bin = $out; Programs = $gameNames }
if ($DoaGameFolder) { $doaCheck.Games = $DoaGameFolder }
if ($NoGames) { $doaCheck.NoGames = $true }
try {
    & "$PSScriptRoot\ngb_checks.ps1" @check
    if (-not (Test-Path "$PSScriptRoot\doa_checks.ps1")) { throw 'tools\doa_checks.ps1 is missing: Dead or Alive''s programs are not checked' }
    & "$PSScriptRoot\doa_checks.ps1" @doaCheck
    # every game goes on after its Direct3D device is reset and made anew, in play, and a menu's background stays (about 25 minutes)
    if (-not $NoGames) {
        & python -I "$root\tools\device_checks.py" $out "$stage-device" $GameFolder ($DoaGameFolder -join ',')
        if ($LASTEXITCODE) { throw "a game does not survive its device made anew (logs and pictures in $stage-device)" }
        Remove-Item -Recurse -Force -LiteralPath "$stage-device"
        # the sound library's HRTF tables as the mixer reads them are the game's own (about two minutes)
        & python -I "$root\tools\hrtf_tables_check.py" $out "$stage-hrtf" $GameFolder ($DoaGameFolder -join ',')
        if ($LASTEXITCODE) { throw "a program's HRTF tables are not the game's own (logs in $stage-hrtf)" }
        Remove-Item -Recurse -Force -LiteralPath "$stage-hrtf"
    }
} catch { Remove-Item -Recurse -Force $stage, $sym; throw "not packed: $($_.Exception.Message)" }

# Entry names with '/', as the zip format says: Windows PowerShell 5.1's Compress-Archive writes '\', which unzip on
# Linux / macOS (Steam Deck and Batocera players) and Python's zipfile take as one long file name (every package to 3.0.0).
function Write-Zip([string]$folder, [string]$zip) {
    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip }
    $archive = [IO.Compression.ZipFile]::Open($zip, 'Create')
    try {
        foreach ($f in Get-ChildItem -LiteralPath $folder -File -Recurse) {
            $entry = $f.FullName.Substring($folder.Length + 1) -replace '\\', '/'
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $f.FullName, $entry, 'Optimal') | Out-Null
        }
    } finally { $archive.Dispose() }
}
Write-Zip $stage "$dist\$name.zip"
Write-Zip $sym "$dist\$name-symbols.zip"
Remove-Item -Recurse -Force $stage, $sym

foreach ($z in "$dist\$name.zip", "$dist\$name-symbols.zip") {
    $h = (Get-FileHash $z -Algorithm SHA256).Hash.ToLower()
    '{0}  {1:N0} bytes  sha256 {2}' -f (Split-Path $z -Leaf), (Get-Item $z).Length, $h
}
