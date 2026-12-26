# deploy_win.ps1 -- requested by Forrest Cowcat: make a folder (and a zip of it) that runs on another
# Windows computer, from a finished build.  No .pdb goes in.
#
#   deploy\deploy_win.cmd                     build_win32, build_motif and build_motif_rhi, whichever are there
#   deploy\deploy_win.cmd -Build build        another build folder
#   deploy\deploy_win.cmd -Qt C:\Qt\6.12.0\msvc2022_64    when the build does not say where its Qt is
#   deploy\deploy_win.cmd -NoZip              the folder only
#
# Output: dist\xephem-<version>-win32-x64 and dist\xephem-<version>-motif-x64, each with xephem.exe, its
# data (xephem\), the Visual C++ runtime DLLs, licenses\ and README.txt; the Motif one also has Qt
# (windeployqt), locale\ and XKeysymDB.  A Motif one built without Qt is -motif-noqt-x64.  Whether a program needs Qt is read from the program itself.
# After CowKit's deploy_msvc.ps1 (cowkit_originals/deploy).
param(
   [string[]] $Build = @(),
   [string] $Qt = '',
   [string] $Version = '4.3.0.74',
   [string] $Out = '',
   [switch] $NoZip
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
if (-not $Out) { $Out = Join-Path $Root 'dist' }

function Fail([string]$what) { Write-Host "deploy_win: $what"; exit 1 }

# the folder with vcruntime140.dll and the others: from the VS command prompt, else from the newest VS
function Find-Crt {
   $redist = @()
   if ($env:VCToolsRedistDir) { $redist += $env:VCToolsRedistDir }
   $pf = ${env:ProgramFiles(x86)}
   if ($pf -and (Test-Path "$pf/Microsoft Visual Studio/Installer/vswhere.exe")) {
      $vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -latest -prerelease -products * -property installationPath
      if ($vs) {
         $redist += Get-ChildItem "$vs/VC/Redist/MSVC" -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -match '^\d+(\.\d+)+$' } | Sort-Object { [version]$_.Name } -Descending |
            ForEach-Object { $_.FullName }
      }
   }
   foreach ($r in $redist) {
      $c = Get-ChildItem (Join-Path $r 'x64') -Directory -Filter 'Microsoft.VC*.CRT' -ErrorAction SilentlyContinue | Select-Object -First 1
      if ($c) { return $c.FullName }
   }
   Fail 'no Visual C++ runtime DLLs found: run this in the x64 Native Tools Command Prompt of Visual Studio'
}

function Find-WinDeployQt([string]$buildDir) {
   $dirs = @()
   if ($Qt) { $dirs += $Qt }
   $cache = Join-Path $buildDir 'CMakeCache.txt'
   if (Test-Path $cache) {
      # Qt6_DIR is <Qt>/lib/cmake/Qt6
      $m = Select-String -LiteralPath $cache -Pattern '^Qt6_DIR:[A-Z]+=(.+)/lib/cmake/Qt6/?\s*$' | Select-Object -First 1
      if ($m) { $dirs += $m.Matches[0].Groups[1].Value }
   }
   foreach ($d in $dirs) {
      $w = Join-Path $d 'bin/windeployqt.exe'
      if (Test-Path $w) { return $w }
   }
   $c = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
   if ($c) { return $c.Source }
   Fail 'windeployqt.exe not found: give the Qt folder with -Qt'
}

function Deploy([string]$buildDir) {
   $exe = Join-Path $buildDir 'xephem.exe'
   if (-not (Test-Path $exe)) { $exe = Join-Path $buildDir 'Release/xephem.exe' }   # Visual Studio's generator
   if (-not (Test-Path $exe)) { Fail "no xephem.exe in $buildDir -- build first" }
   $text = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes((Resolve-Path $exe).Path))
   if ($text.Contains('VCRUNTIME140D.dll')) { Fail "$exe is a Debug build: build with -DCMAKE_BUILD_TYPE=Release" }
   $isQt = $text.Contains('Qt6Gui.dll')
   $isMotif = Test-Path (Join-Path $buildDir 'XKeysymDB')
   $kind = $(if (-not $isMotif) { 'win32' } elseif ($isQt) { 'motif' } else { 'motif-noqt' })
   $dir = Join-Path $Out "xephem-$Version-$kind-x64"
   Write-Host "== $exe -> $dir"

   if (Test-Path $dir) {
      if (-not (Test-Path (Join-Path $dir 'xephem.exe'))) { Fail "$dir is there and is not one of ours: move it away" }
      Remove-Item -Recurse -Force $dir
   }
   New-Item -ItemType Directory -Force -Path $dir | Out-Null
   Copy-Item $exe $dir

   # the data: xephem.exe looks for xephem\ beside itself (GUI/xephem/finddata.cpp)
   $data = New-Item -ItemType Directory -Path (Join-Path $dir 'xephem')
   foreach ($d in 'auxil', 'catalogs', 'fits', 'gallery', 'help', 'lo') {
      Copy-Item -Recurse (Join-Path $Root "GUI/xephem/$d") $data.FullName
   }
   if ($isMotif) {   # cowkit_x11 looks for these beside the program
      Copy-Item -Recurse (Join-Path $buildDir 'locale') $dir
      Copy-Item (Join-Path $buildDir 'XKeysymDB') $dir
   }

   if ($isQt) {
      $w = Find-WinDeployQt $buildDir
      Write-Host "== $w"
      & $w --release --no-translations --no-compiler-runtime --no-opengl-sw (Join-Path $dir 'xephem.exe') | Out-Host
      if ($LASTEXITCODE -ne 0) { Fail 'windeployqt failed' }
      if (-not (Test-Path (Join-Path $dir 'platforms/qwindows.dll'))) { Fail 'windeployqt gave no platforms\qwindows.dll' }
   }
   $crt = Find-Crt
   Write-Host "== $crt"
   Get-ChildItem $crt -Filter *.dll | Copy-Item -Destination $dir

   $lic = (New-Item -ItemType Directory -Path (Join-Path $dir 'licenses')).FullName
   $files = [ordered]@{
      'LICENSE' = 'XEphem.txt'
      'libjpegd/README' = 'libjpeg.txt'; 'deploy/licenses/libpng.txt' = 'libpng.txt'; 'libz/README' = 'zlib.txt'; 'liblilxml/LICENSE' = 'lilxml.txt'
      'third_party/cowkit_0.39.03/LICENSE' = 'CowKit.txt'
      'third_party/cowkit_0.39.03/cowkit_x11/x11ColorNames_LICENSE.txt' = 'CowKit_color_names.txt'
      'third_party/cowkit_0.39.03/cowkit_x11/fonts/NOTICE.txt' = 'CowKit_fonts.txt'
      'third_party/cowkit_0.39.03/cowkit_x11/core/mi/NOTICE.txt' = 'CowKit_mi.txt'
   }
   if ($isMotif) {
      $files['third_party/motif/COPYING'] = 'Motif_LGPL-2.1.txt'
      foreach ($l in 'libX11', 'libXext', 'libXt', 'libXmu') { $files["third_party/x11/$l/COPYING"] = "$l.txt" }
   }
   if ($isQt) {
      $files['deploy/licenses/Qt_LGPL-3.0.txt'] = 'Qt_LGPL-3.0.txt'
      $files['deploy/licenses/Qt_GPL-3.0.txt'] = 'Qt_GPL-3.0.txt'
   }
   foreach ($f in $files.Keys) { Copy-Item (Join-Path $Root $f) (Join-Path $lic $files[$f]) }

   $name = $(if ($isMotif) { 'the original Motif interface' } else { 'the native Win32 interface' })
   $readme = @("XEphem $Version for Windows, 64-bit: $name", '',
      'Start xephem.exe. Nothing has to be installed; keep the folder together.',
      'Your settings are kept in %USERPROFILE%\.xephem.', '',
      'Source: https://github.com/forrestcowcat/xephem-win32',
      'Licenses: see the licenses folder.')
   if ($isMotif) { $readme += 'Motif is under the LGPL 2.1; its source and the build files are in the source above.' }
   if ($isQt) { $readme += 'This program uses Qt 6 (https://www.qt.io) under the LGPL 3, as separate DLLs that you may replace. Source: https://download.qt.io' }
   [System.IO.File]::WriteAllText((Join-Path (Resolve-Path $dir).Path 'README.txt'), (($readme -join "`r`n") + "`r`n"))

   Get-ChildItem -Recurse $dir -Filter *.pdb | Remove-Item -Force
   $size = (Get-ChildItem -Recurse -File $dir | Measure-Object -Property Length -Sum).Sum
   Write-Host ("== ready: {0} ({1:N0} MB)" -f $dir, ($size / 1MB))
   if (-not $NoZip) {
      if (Test-Path "$dir.zip") { Remove-Item "$dir.zip" }
      Compress-Archive -Path $dir -DestinationPath "$dir.zip"
      Write-Host ("== ready: {0}.zip ({1:N0} MB)" -f $dir, ((Get-Item "$dir.zip").Length / 1MB))
   }
}

if (-not $Build) {
   $Build = @('build_win32', 'build_motif', 'build_motif_rhi' | ForEach-Object { Join-Path $Root $_ } | Where-Object { Test-Path $_ })
   if (-not $Build) { Fail 'no build_win32 or build_motif here: build first, or give the build folder with -Build' }
}
foreach ($b in $Build) { Deploy $b }
