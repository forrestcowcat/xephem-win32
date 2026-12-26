# deploy_msvc_consed_compare.ps1 -- CowKit 0.16.9: on Windows, Consed's own deploy_msvc.ps1 and
# CowKit's cowkit_originals/deploy/deploy_msvc.ps1 (with Consed's settings) run on the same Consed
# build: the same package folder.  Run it in the "x64 Native Tools Command Prompt" of Visual
# Studio, with the Qt's bin folder on the PATH, as Consed's deploy:
#   powershell -NoProfile -ExecutionPolicy Bypass -File deploy_msvc_consed_compare.ps1 -Consed <built Consed tree> -CowKit <cowkit dir> [-ConsedHome <dir>] [-Perl <dir>]
# Compared: every file of the two folders (path and SHA-256), but consed_qt6.bat without its rem
# lines (they say who wrote it).  Each script makes its folder under a work folder of its own; the
# Consed tree is not changed (its own deploy writes only into the given -o folder).  Exit code:
# the number of differences.  The installers (-s) are not compared (Inno Setup's output differs by
# its time stamp); build both with -s by hand to see that app.iss compiles.
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
param(
   [Parameter(Mandatory = $true)] [string] $Consed,
   [Parameter(Mandatory = $true)] [string] $CowKit,
   [string] $ConsedHome = $env:CONSED_HOME,
   [string] $Perl = ''
)
$ErrorActionPreference = 'Stop'
$Consed = (Resolve-Path $Consed).Path
$CowKit = (Resolve-Path $CowKit).Path
$Work = Join-Path $env:TEMP ("cowkit_deploy_compare_" + (Get-Date -Format 'yyyyMMdd_HHmmss'))
New-Item -ItemType Directory -Path $Work | Out-Null
Write-Host "work folder: $Work"

# Consed's settings, as Consed's scripts have them written in
$conf = Join-Path $Work 'consed.conf'
[System.IO.File]::WriteAllText($conf, @'
PROG="consed_qt6"
PRO_FILE="skeleton.pro"
APP_NAME="Consed 29 (Qt 6)"
APP_SHORT="consed"
README="INTEGRATION_README.md"
HOME_FOLDER="consed_home"
HOME_VARIABLE="CONSED_HOME"
HOME_FILE_VARIABLES="PHRED_PARAMETER_FILE=lib/phredpar.dat"
VARIANT_MARKER=" Qt6 build"
VARIANT_SUFFIX="_norhi"
WIN_EXE="release\\consed_qt6.exe"
WIN_PLUGIN_DIRS="multimedia tls"
WIN_HOME_EXES_NEXT_TO_EXE="yes"
WIN_LICENSES="third_party/zlib-1.3.1/LICENSE=zlib-1.3.1.txt third_party/tre-0.9.0/LICENSE=tre-0.9.0.txt third_party/msvc_qt/dirent_LICENSE=dirent.txt third_party/msvc_qt/getopt_LICENSE=getopt.txt"
WIN_APP_ID="{{2B920625-577C-4995-963F-855208EB5492}"
WIN_APP_DIR="Consed29_qt6"
WIN_PUBLISHER="Forrest Cowcat"
WIN_APP_VERNAME="(pure Qt port)"
WIN_INSTALL_DELETE="consed.exe consed.bat"
'@)

$common = @()
if ($ConsedHome) { $common += @('-c', $ConsedHome) }
if ($Perl) { $common += @('-p', $Perl) }
$outConsed = Join-Path $Work 'consed'
$outCowKit = Join-Path $Work 'cowkit'
Push-Location $Consed
try {
   Write-Host "== Consed's deploy_msvc.ps1" -ForegroundColor Cyan
   & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Consed 'deploy_msvc.ps1') -o $outConsed @common
   $rc1 = $LASTEXITCODE
   Write-Host "== CowKit's deploy_msvc.ps1" -ForegroundColor Cyan
   & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $CowKit 'cowkit_originals\deploy\deploy_msvc.ps1') -f $conf -o $outCowKit @common
   $rc2 = $LASTEXITCODE
} finally { Pop-Location }

function Describe([string]$dir) {
   $list = @{}
   foreach ($f in (Get-ChildItem -Recurse -File $dir)) {
      $rel = $f.FullName.Substring($dir.Length + 1)
      if ($rel -eq 'consed_qt6.bat') {
         $text = ([System.IO.File]::ReadAllText($f.FullName) -split "`r`n" | Where-Object { $_ -notmatch '^rem ' }) -join "`r`n"
         $list[$rel] = 'bat:' + $text
      } else {
         $list[$rel] = (Get-FileHash -Algorithm SHA256 $f.FullName).Hash
      }
   }
   return $list
}
$diffs = 0
if ($rc1 -ne 0 -or $rc2 -ne 0) { Write-Host "exit codes: Consed $rc1, CowKit $rc2" -ForegroundColor Red; $diffs++ }
if ((Test-Path $outConsed) -and (Test-Path $outCowKit)) {
   $a = Describe $outConsed; $b = Describe $outCowKit
   foreach ($k in ($a.Keys + $b.Keys | Sort-Object -Unique)) {
      if (-not $a.ContainsKey($k)) { Write-Host "only CowKit's: $k" -ForegroundColor Red; $diffs++ }
      elseif (-not $b.ContainsKey($k)) { Write-Host "only Consed's: $k" -ForegroundColor Red; $diffs++ }
      elseif ($a[$k] -ne $b[$k]) { Write-Host "different: $k" -ForegroundColor Red; $diffs++ }
   }
   Write-Host "$($a.Count) files in Consed's folder, $($b.Count) in CowKit's, $diffs differences"
} else { Write-Host "a folder is missing" -ForegroundColor Red; $diffs++ }
if ($diffs -eq 0) { Write-Host "SAME" -ForegroundColor Green }
exit $diffs
