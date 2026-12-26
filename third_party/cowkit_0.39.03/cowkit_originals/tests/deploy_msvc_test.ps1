# deploy_msvc_test.ps1 -- CowKit 0.16.9: the parts of cowkit_originals/deploy/deploy_msvc.ps1 and
# app.iss that can run without Visual Studio, Qt's windeployqt and Inno Setup:
#   pwsh -File deploy_msvc_test.ps1 <cowkit dir> [<consed dir>]   (Windows: powershell -File ...)
# Checked: the settings are read as the shell reads them (a value from a setting above it, \$,
# \\, \", a value over several lines skipped, comments); the .bat with and without a home folder
# (every line); the errors for a missing settings file and missing settings; the help; app.iss's
# #if / #endif balance, that every {#Name} it uses is a define it checks or makes, and nothing of
# Consed's outside its comments.  With the
# Consed tree: CowKit's .bat with Consed's settings is Consed's own (deploy_msvc.ps1 29.2.5.64,
# its rem lines aside).  Exit code: the number of failed checks.
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
param([Parameter(Mandatory = $true)] [string] $CowKit, [string] $Consed = '')

$ErrorActionPreference = 'Stop'
$Deploy = Join-Path $CowKit 'cowkit_originals/deploy/deploy_msvc.ps1'
$Iss = Join-Path $CowKit 'cowkit_originals/deploy/app.iss'
$PsExe = (Get-Process -Id $PID).Path
$Work = Join-Path ([System.IO.Path]::GetTempPath()) ("cowkit_deploy_msvc_test_" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $Work | Out-Null
$script:Pass = 0; $script:Fail = 0
function Ok([string]$what, [bool]$cond, [string]$detail = '') {
   if ($cond) { $script:Pass++ } else { $script:Fail++; Write-Host "FAIL: $what $detail" }
}
# runs deploy_msvc.ps1 in its own PowerShell (it calls exit); returns @(exit code, output)
function Run-Deploy([string[]]$arguments) {
   $out = & $PsExe -NoProfile -ExecutionPolicy Bypass -File $Deploy @arguments 2>&1 | Out-String
   return @($LASTEXITCODE, $out)
}
function Lines([string]$file) { return @([System.IO.File]::ReadAllText($file) -split "`r`n" | Where-Object { $_ -ne '' }) }

try {
   # ---- the settings
   $conf = Join-Path $Work 'settings.conf'
   [System.IO.File]::WriteAllText($conf, @'
# a comment
PROG="myapp"
A="x \$HOME y"
DEB_DEST="/opt/myapp"
DEB_DESCRIPTION="line one
Installed in $DEB_DEST
last"
B="in $DEB_DEST and ${PROG}"
WIN_EXE="build\\myapp.exe"
Q="say \"hi\""
EMPTY=""
APP_NAME="My App"
'@)
   $r = Run-Deploy @('-f', $conf, '-PrintSettings')
   $got = @($r[1] -split "`r?`n" | Where-Object { $_ -ne '' })
   $want = @('A=x $HOME y', 'APP_NAME=My App', 'B=in /opt/myapp and myapp', 'DEB_DEST=/opt/myapp', 'EMPTY=', 'PROG=myapp', 'Q=say "hi"', 'WIN_EXE=build\myapp.exe')
   Ok 'settings: exit code' ($r[0] -eq 0)
   Ok 'settings: as the shell reads them' (($got -join '|') -eq ($want -join '|')) ("got: " + ($got -join '|'))

   # ---- the .bat with a home folder and two file variables
   $confHome = Join-Path $Work 'home.conf'
   [System.IO.File]::WriteAllText($confHome, @'
PROG="myapp"
APP_NAME="My App"
APP_SHORT="my app"
HOME_FOLDER="myapp_home"
HOME_VARIABLE="MYAPP_HOME"
HOME_FILE_VARIABLES="MYAPP_SETTINGS=lib/settings.dat MYAPP_DATA=lib/data.bin"
'@)
   $d1 = Join-Path $Work 'bat1'; New-Item -ItemType Directory -Path $d1 | Out-Null
   $r = Run-Deploy @('-f', $confHome, '-LauncherOnly', $d1)
   Ok '.bat (home): exit code' ($r[0] -eq 0) $r[1]
   $want = @(
      '@echo off',
      'rem myapp.bat -- starts myapp with MYAPP_HOME (and the bundled perl)',
      'rem (CowKit deploy_msvc.ps1)',
      'if defined MYAPP_HOME if exist "%MYAPP_HOME%\" goto :home_set',
      'set "CH=%LOCALAPPDATA%\myapp_home"',
      'if not exist "%CH%\" if exist "%~dp0myapp_home\" (',
      '   echo my app: copying myapp_home to "%CH%"',
      '   xcopy /E /I /Q /Y "%~dp0myapp_home" "%CH%" >nul',
      ')',
      'if not exist "%CH%\" set "CH=%~dp0myapp_home"',
      'set "MYAPP_HOME=%CH%"',
      'if exist "%CH%\bin" set "PATH=%CH%\bin;%PATH%"',
      'if exist "%CH%\lib\settings.dat" set "MYAPP_SETTINGS=%CH%\lib\settings.dat"',
      'if exist "%CH%\lib\data.bin" set "MYAPP_DATA=%CH%\lib\data.bin"',
      ':home_set',
      'if exist "%~dp0perl\bin\perl.exe" set "PATH=%~dp0perl\bin;%PATH%"',
      'start "" "%~dp0myapp.exe" %*')
   $bat = Join-Path $d1 'myapp.bat'
   Ok '.bat (home): every line' ((Test-Path $bat) -and ((Lines $bat) -join "`n") -eq ($want -join "`n"))
   Ok '.bat (home): CRLF line ends' ((Test-Path $bat) -and [System.IO.File]::ReadAllText($bat).Contains("`r`n") -and -not [System.IO.File]::ReadAllText($bat).Replace("`r`n", '').Contains("`n"))

   # ---- the .bat without a home folder
   $confPlain = Join-Path $Work 'plain.conf'
   [System.IO.File]::WriteAllText($confPlain, "PROG=""tool""`nAPP_NAME=""Tool""`n")
   $d2 = Join-Path $Work 'bat2'; New-Item -ItemType Directory -Path $d2 | Out-Null
   $r = Run-Deploy @('-f', $confPlain, '-LauncherOnly', $d2)
   $want = @('@echo off', 'rem tool.bat -- starts tool (and the bundled perl)', 'rem (CowKit deploy_msvc.ps1)',
             'if exist "%~dp0perl\bin\perl.exe" set "PATH=%~dp0perl\bin;%PATH%"', 'start "" "%~dp0tool.exe" %*')
   Ok '.bat (no home): every line' ((Test-Path (Join-Path $d2 'tool.bat')) -and ((Lines (Join-Path $d2 'tool.bat')) -join "`n") -eq ($want -join "`n"))

   # ---- errors and help
   $r = Run-Deploy @('-f', (Join-Path $Work 'nothing.conf'))
   Ok 'no settings file: an error' (($r[0] -ne 0) -and $r[1].Contains('no settings file')) $r[1]
   $confNoName = Join-Path $Work 'noname.conf'
   [System.IO.File]::WriteAllText($confNoName, "PROG=""tool""`n")
   $r = Run-Deploy @('-f', $confNoName, '-LauncherOnly', $d2)
   Ok 'no APP_NAME: an error' (($r[0] -ne 0) -and $r[1].Contains('APP_NAME is not set')) $r[1]
   $r = Run-Deploy @('-h')
   Ok 'help' (($r[0] -eq 0) -and $r[1].StartsWith('deploy_msvc.ps1 -- CowKit') -and $r[1].Contains('-s       also make the installer'))

   # ---- app.iss: #if balance, and every {#Name} is checked or made
   $issText = [System.IO.File]::ReadAllText($Iss)
   $depth = 0; $balanced = $true
   foreach ($l in ($issText -split "`r?`n")) {
      if ($l -match '^\s*#(if|ifdef|ifndef)\b') { $depth++ }
      elseif ($l -match '^\s*#endif\b') { $depth--; if ($depth -lt 0) { $balanced = $false } }
   }
   Ok 'app.iss: #if / #endif balanced' ($balanced -and $depth -eq 0) "depth $depth"
   $known = @{}
   foreach ($m in [regex]::Matches($issText, '#(?:ifdef|ifndef|define)\s+([A-Za-z0-9_]+)')) { $known[$m.Groups[1].Value] = $true }
   $unknown = @()
   foreach ($m in [regex]::Matches($issText, '\{#([A-Za-z_][A-Za-z0-9_]*)')) {
      $n = $m.Groups[1].Value
      if ($n -eq 'ExtractFilePath') { continue }   # an ISPP function
      if (-not $known.ContainsKey($n)) { $unknown += $n }
   }
   Ok 'app.iss: every {#Name} is a define it checks or makes' ($unknown.Count -eq 0) ($unknown -join ', ')
   $issCode = ($issText -split "`r?`n" | Where-Object { $_ -notmatch '^\s*;' }) -join "`n"   # the comments tell where it came from
   Ok 'app.iss: nothing of Consed''s outside the comments' (-not ($issCode -match '(?i)consed|phred'))

   # ---- with the Consed tree: Consed's own .bat
   if ($Consed) {
      $consedPs1 = [System.IO.File]::ReadAllText((Join-Path $Consed 'deploy_msvc.ps1'))
      $m = [regex]::Match($consedPs1, "(?s)\`$Bat = @'\r?\n(.*?)\r?\n'@")
      Ok 'Consed: its .bat text found' $m.Success
      $consedBat = @($m.Groups[1].Value.Replace('PROGNAME', 'consed_qt6') -split "\r?\n" | Where-Object { $_ -notmatch '^rem ' -and $_ -ne '' })
      $confConsed = Join-Path $Work 'consed.conf'
      [System.IO.File]::WriteAllText($confConsed, @'
PROG="consed_qt6"
APP_NAME="Consed 29 (Qt 6)"
APP_SHORT="consed"
HOME_FOLDER="consed_home"
HOME_VARIABLE="CONSED_HOME"
HOME_FILE_VARIABLES="PHRED_PARAMETER_FILE=lib/phredpar.dat"
'@)
      $d3 = Join-Path $Work 'bat3'; New-Item -ItemType Directory -Path $d3 | Out-Null
      $r = Run-Deploy @('-f', $confConsed, '-LauncherOnly', $d3)
      $ours = @(Lines (Join-Path $d3 'consed_qt6.bat') | Where-Object { $_ -notmatch '^rem ' })
      Ok 'Consed: CowKit''s .bat with Consed''s settings is Consed''s own (rem lines aside)' (($ours -join "`n") -eq ($consedBat -join "`n")) ("`nCowKit:`n" + ($ours -join "`n") + "`nConsed:`n" + ($consedBat -join "`n"))
   }
} finally {
   Remove-Item -Recurse -Force $Work -ErrorAction SilentlyContinue
}
Write-Host "Totals: $script:Pass passed, $script:Fail failed"
exit $script:Fail
