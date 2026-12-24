# deploy_msvc.ps1 -- CowKit 0.16.9 (requested by Forrest Cowcat): makes a folder with everything a
# Qt 6 program built with MSVC needs to run on another Windows computer, and if asked a zip of it
# and an installer (Inno Setup, app.iss).  Written anew from the Consed Qt port's deploy_msvc.ps1
# (29.0.5.03 to 29.2.5.64); what was Consed's is now in the settings file (deploy.conf, the same
# one deploy_linux.sh reads; see deploy.conf.example), and the Qt 5 / Windows 7 parts (the -w7
# build, VC142, the UCRT DLLs, OpenSSL 1.1) are left out: CowKit's Qt 5 side is part 4's.
# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
#
# Run it in the "x64 Native Tools Command Prompt" of Visual Studio (it needs VCToolsRedistDir
# from there; arm64: the "x64_arm64 Cross Tools Command Prompt"), in the program's source
# folder, after building, with the Qt's bin folder on the PATH (or -q <qmake>):
#
#   deploy_msvc.bat [options]
#   (or: powershell -ExecutionPolicy Bypass -File deploy_msvc.ps1 [options])
#
#   -f FILE  the settings (default: deploy.conf)
#   -o DIR   the output folder (default: <program>-<version>-win_<arch>[suffix])
#   -e EXE   the program to deploy (default: WIN_EXE, else release\<PROG>.exe)
#   -c DIR   the home folder to bundle (HOME_FOLDER: its bin\ and lib\; default: the value of
#            the HOME_VARIABLE variable; without one, none is bundled)
#   -p DIR   a portable perl to bundle, e.g. C:\strawberry\perl (the folder with
#            bin\perl.exe); without it, the other computer needs its own perl if the program
#            uses one
#   -q QMAKE the qmake to ask (default: qmake on the PATH); arm64, cross-built on an x64 PC:
#            C:\Qt\<version>\msvc2022_arm64\bin\host-qmake.bat
#   -z       also make DIR.zip
#   -s       also make the installer with Inno Setup (ISCC.exe), from app.iss (next to this
#            script), in installer\ (<program>-<version>-win_<arch>-installer.exe)
#   -h       this help
#
# The CPU (x64 or arm64) is read from the exe's PE header; a build with VARIANT_MARKER in it gets
# VARIANT_SUFFIX in its name.  What goes into the folder: <PROG>.exe (and its .pdb, if there);
# the Qt DLLs and plugins (windeployqt, plus WIN_PLUGIN_DIRS); the Visual C++ runtime DLLs from
# VCToolsRedistDir, next to the exe, so the folder runs as soon as it is unzipped;
# <HOME_FOLDER>\ (with -c), and with WIN_HOME_EXES_NEXT_TO_EXE="yes" the .exe in its bin\ also
# next to the program; perl\ (with -p); <PROG>.bat (it copies <HOME_FOLDER> to
# %LOCALAPPDATA%\<HOME_FOLDER> at the first start and sets HOME_VARIABLE, PATH and
# HOME_FILE_VARIABLES); README.txt (README); licenses\ (WIN_LICENSES).  The installer also
# carries vc_redist.<arch>.exe and runs it when the Visual C++ runtime is not installed or is
# older than the one the program is built with.

param(
   [Alias('f')] [string] $Conf = 'deploy.conf',
   [Alias('o')] [string] $Out = '',
   [Alias('e')] [string] $Exe = '',
   [Alias('c')] [string] $HomeDir = $null,
   [Alias('p')] [string] $Perl = '',
   [Alias('q')] [string] $Qmake = '',
   [Alias('z')] [switch] $Zip,
   [Alias('s')] [switch] $Setup,
   [Alias('h')] [switch] $Help,
   # for the tests (tests/deploy_msvc_test.ps1): only write <PROG>.bat into this folder, or only
   # print the settings as read (NAME=value, sorted)
   [string] $LauncherOnly = '',
   [switch] $PrintSettings
)

$ErrorActionPreference = 'Stop'

if ($Help) {
   foreach ($l in (Get-Content $PSCommandPath)) {
      if ($l -notmatch '^#') { break }
      $l -replace '^# ?', ''
   }
   exit 0
}

# ---- the settings: NAME="value" lines (the shell's syntax, as deploy_linux.sh reads them);
# $NAME in a value is a setting above it; \\ is one backslash, as in the shell.  A value over several lines (DEB_DESCRIPTION) is for
# the .deb only and is skipped here.
function Read-Settings([string]$file) {
   $s = @{}
   $lines = Get-Content -LiteralPath $file -Encoding UTF8
   $inMulti = $false
   foreach ($l in $lines) {
      if ($inMulti) { if ($l -match '"\s*$') { $inMulti = $false }; continue }
      if ($l -match '^\s*(#|$)') { continue }
      if ($l -match '^\s*([A-Z_][A-Z0-9_]*)="(.*)"\s*$') {
         $name = $Matches[1]; $v = $Matches[2]
         # as the shell reads a "..." value: \$ is a $, $NAME / ${NAME} a setting above, \\ a \, \" a "
         $v = $v.Replace('\$', [string][char]1)
         $v = [regex]::Replace($v, '\$\{?([A-Z_][A-Z0-9_]*)\}?', { param($m) if ($s.ContainsKey($m.Groups[1].Value)) { $s[$m.Groups[1].Value] } else { '' } })
         $v = $v.Replace('\\', '\').Replace('\"', '"').Replace([string][char]1, '$')
         $s[$name] = $v
      } elseif ($l -match '^\s*([A-Z_][A-Z0-9_]*)="') { $inMulti = $true }
   }
   return $s
}
if (-not (Test-Path -LiteralPath $Conf)) { Write-Host "no settings file $Conf (-f FILE; see deploy.conf.example)"; exit 1 }
$S = Read-Settings $Conf
if ($PrintSettings) { foreach ($k in ($S.Keys | Sort-Object)) { "$k=$($S[$k])" }; exit 0 }
function Setting([string]$name, [string]$default = '') { if ($S.ContainsKey($name) -and $S[$name] -ne '') { return $S[$name] } else { return $default } }
foreach ($v in 'PROG', 'APP_NAME') { if (-not (Setting $v)) { Write-Host "$Conf`: $v is not set"; exit 1 } }
$ProgName = Setting 'PROG'
$ShortName = Setting 'APP_SHORT' $ProgName   # the name in the .bat's message (Consed: consed)
$HomeFolder = Setting 'HOME_FOLDER'
$HomeVariable = Setting 'HOME_VARIABLE'
# NAME=relative/path pairs, the path with \ for Windows
$FileVariables = @()
foreach ($fv in ((Setting 'HOME_FILE_VARIABLES') -split '\s+' | Where-Object { $_ -match '=' })) {
   $FileVariables += ,@($fv.Split('=', 2)[0], $fv.Split('=', 2)[1].Replace('/', '\'))
}

# ---- <PROG>.bat: for the unzipped folder.  The home folder lives in %LOCALAPPDATA%\<HOME_FOLDER>;
# at the first start it is copied there from this folder's (the master copy).  A HOME_VARIABLE
# the user has set, and whose folder exists, is left alone.
function Write-Launcher([string]$dir) {
   $b = New-Object System.Collections.Generic.List[string]
   $b.Add('@echo off')
   if ($HomeFolder -and $HomeVariable) {
      $b.Add("rem $ProgName.bat -- starts $ProgName with $HomeVariable (and the bundled perl)")
      $b.Add("rem (CowKit deploy_msvc.ps1)")
      $b.Add("if defined $HomeVariable if exist ""%$HomeVariable%\"" goto :home_set")
      $b.Add("set ""CH=%LOCALAPPDATA%\$HomeFolder""")
      $b.Add("if not exist ""%CH%\"" if exist ""%~dp0$HomeFolder\"" (")
      $b.Add("   echo ${ShortName}: copying $HomeFolder to ""%CH%""")
      $b.Add("   xcopy /E /I /Q /Y ""%~dp0$HomeFolder"" ""%CH%"" >nul")
      $b.Add(')')
      $b.Add("if not exist ""%CH%\"" set ""CH=%~dp0$HomeFolder""")
      $b.Add("set ""$HomeVariable=%CH%""")
      $b.Add('if exist "%CH%\bin" set "PATH=%CH%\bin;%PATH%"')
      foreach ($fv in $FileVariables) { $b.Add("if exist ""%CH%\$($fv[1])"" set ""$($fv[0])=%CH%\$($fv[1])""") }
      $b.Add(':home_set')
   } else {
      $b.Add("rem $ProgName.bat -- starts $ProgName (and the bundled perl)")
      $b.Add("rem (CowKit deploy_msvc.ps1)")
   }
   $b.Add('if exist "%~dp0perl\bin\perl.exe" set "PATH=%~dp0perl\bin;%PATH%"')
   $b.Add("start """" ""%~dp0$ProgName.exe"" %*")
   [System.IO.File]::WriteAllText((Join-Path (Resolve-Path $dir) "$ProgName.bat"), (($b -join "`r`n") + "`r`n"))
}
if ($LauncherOnly) { Write-Launcher $LauncherOnly; exit 0 }

# ---- the version
$Version = Setting 'VERSION'
if (-not $Version -and (Setting 'PRO_FILE')) {
   $m = Select-String -LiteralPath (Setting 'PRO_FILE') -Pattern '^VERSION\s*=\s*(\S+)' | Select-Object -First 1
   if ($m) { $Version = $m.Matches[0].Groups[1].Value }
}
if (-not $Version) { Write-Host "no version: set VERSION, or PRO_FILE (a qmake .pro with VERSION = ...), in $Conf"; exit 1 }
if ($null -eq $HomeDir) { $HomeDir = $(if ($HomeVariable) { [Environment]::GetEnvironmentVariable($HomeVariable) } else { '' }) }

# ---- the Qt
if ($Qmake) {
   if (-not (Test-Path $Qmake)) { Write-Host "-q $Qmake`: no such file"; exit 1 }
   $Qmake = (Resolve-Path $Qmake).Path
} else {
   $QmakeCmd = Get-Command qmake -ErrorAction SilentlyContinue
   if ($QmakeCmd) { $Qmake = $QmakeCmd.Source }
}
if (-not $Qmake) {
   Write-Host "qmake not found: put the Qt's bin folder on the PATH, or -q <qmake>"
   Write-Host "   (arm64: -q C:\Qt\<version>\msvc2022_arm64\bin\host-qmake.bat)"
   exit 1
}
Write-Host "== qmake: $Qmake"
$QtVersion = (& $Qmake -query QT_VERSION).Trim()
if ([int]($QtVersion.Split('.')[0]) -lt 6) { Write-Host "Qt ${QtVersion}: this script is for Qt 6 (CowKit's Qt 5 side is part 4's)"; exit 1 }
Write-Host "== Qt $QtVersion"

if (-not $Exe) { $Exe = Setting 'WIN_EXE' "release\$ProgName.exe" }
if (-not (Test-Path $Exe)) { Write-Host "no $Exe -- build first"; exit 1 }
$ExeBytes = [System.IO.File]::ReadAllBytes((Resolve-Path $Exe).Path)
$ExeText = [System.Text.Encoding]::ASCII.GetString($ExeBytes)
if (-not $ExeText.Contains('Qt6Core')) { Write-Host "$Exe was not built with Qt 6"; exit 1 }
$Marker = Setting 'VARIANT_MARKER'
$Suffix = $(if ($Marker -and $ExeText.Contains($Marker)) { Setting 'VARIANT_SUFFIX' } else { '' })

# the CPU the exe is for, from its PE header's Machine (0x8664 x64, 0xAA64 arm64); the Qt must
# be for the same CPU
$PeOffset = [System.BitConverter]::ToInt32($ExeBytes, 0x3C)
$Machine = [System.BitConverter]::ToUInt16($ExeBytes, $PeOffset + 4)
switch ($Machine) {
   0x8664 { $Arch = 'x64';   $ArchName = 'amd64' }
   0xAA64 { $Arch = 'arm64'; $ArchName = 'arm64' }
   default { Write-Host ("$Exe is for an unknown CPU (PE Machine 0x{0:X4})" -f $Machine); exit 1 }
}
$QtPrefix = (& $Qmake -query QT_INSTALL_PREFIX).Trim()
if (($Arch -eq 'arm64') -ne ($QtPrefix -match 'arm64')) {
   Write-Host "$Exe is $Arch, but the Qt is $QtPrefix"
   Write-Host "   (arm64: -q C:\Qt\<version>\msvc2022_arm64\bin\host-qmake.bat; x64: msvc2022_64\bin on the PATH)"
   exit 1
}
$Platform = "win_$ArchName$Suffix"
Write-Host "== $Exe`: $Arch$(if ($Suffix) { " ($Marker`: $Suffix)" })"

if (-not $Out) { $Out = "$ProgName-$Version-$Platform" }
$SetupName = "$ProgName-$Version-$Platform-installer"
Write-Host "== $ProgName $Version -> $Out"
if (Test-Path $Out) { Remove-Item -Recurse -Force $Out }
New-Item -ItemType Directory -Path $Out | Out-Null
Copy-Item $Exe $Out
$ExeName = Split-Path $Exe -Leaf
$Pdb = [System.IO.Path]::ChangeExtension($Exe, '.pdb')
if (Test-Path $Pdb) { Copy-Item $Pdb $Out }

# ---- Qt DLLs and plugins: windeployqt from the Qt's host tools (QT_HOST_BINS; for the arm64 kit
# the x64 Qt's), for arm64 with the arm64 kit's qtpaths, so it takes the arm64 DLLs
$WinDeployQtExe = Join-Path (& $Qmake -query QT_HOST_BINS).Trim() 'windeployqt.exe'
if (-not (Test-Path $WinDeployQtExe)) {
   $c = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
   $WinDeployQtExe = $(if ($c) { $c.Source } else { $null })
}
if (-not $WinDeployQtExe) { Write-Host "windeployqt not found: put the Qt's bin folder on the PATH"; exit 1 }
$WinDeployQtArgs = @()
if ($Arch -eq 'arm64') {
   $QtBins = (& $Qmake -query QT_INSTALL_BINS).Trim()
   $QtPaths = @( (Join-Path $QtBins 'host-qtpaths.bat'), (Join-Path $QtBins 'qtpaths.bat') ) |
      Where-Object { Test-Path $_ } | Select-Object -First 1
   if (-not $QtPaths) { Write-Host "no host-qtpaths.bat / qtpaths.bat in $QtBins (the arm64 kit)"; exit 1 }
   $WinDeployQtArgs += @( '--qtpaths', $QtPaths )
}
Write-Host "== windeployqt: $WinDeployQtExe $($WinDeployQtArgs -join ' ')"
# the Visual C++ runtime is copied below (the DLLs, not windeployqt's vc_redist)
& $WinDeployQtExe @WinDeployQtArgs --release --no-translations --no-compiler-runtime (Join-Path $Out $ExeName)
if ($LASTEXITCODE -ne 0) { Write-Host "windeployqt failed"; exit 1 }
# plugin folders windeployqt may leave out (Consed: multimedia, tls)
$QtPlugins = (& $Qmake -query QT_INSTALL_PLUGINS).Trim()
foreach ($d in ((Setting 'WIN_PLUGIN_DIRS') -split '\s+' | Where-Object { $_ })) {
   $src = Join-Path $QtPlugins $d
   $dst = Join-Path $Out $d
   if ((Test-Path $src) -and -not (Test-Path $dst)) {
      New-Item -ItemType Directory -Path $dst | Out-Null
      Get-ChildItem $src -Filter *.dll | Where-Object { $_.Name -notmatch 'd\.dll$' } | Copy-Item -Destination $dst
   }
}

# ---- the Visual C++ runtime DLLs, next to the exe; the exe's CPU picks the folder and vc_redist
$RedistDir = $env:VCToolsRedistDir
if (-not $RedistDir) {
   if ($Arch -eq 'arm64') { Write-Host "VCToolsRedistDir is not set: run this in the x64_arm64 Cross Tools Command Prompt of Visual Studio" }
   else { Write-Host "VCToolsRedistDir is not set: run this in the x64 Native Tools Command Prompt of Visual Studio" }
   exit 1
}
$CrtDir = Get-ChildItem (Join-Path $RedistDir $Arch) -Directory -Filter 'Microsoft.VC*.CRT' | Select-Object -First 1
if (-not $CrtDir) { Write-Host "no $Arch\Microsoft.VC*.CRT in $RedistDir"; exit 1 }
Get-ChildItem $CrtDir.FullName -Filter *.dll | Copy-Item -Destination $Out
Write-Host "== Visual C++ runtime ($($CrtDir.Name)):"
Get-ChildItem $CrtDir.FullName -Filter *.dll | ForEach-Object { Write-Host "   $($_.Name)" }
$VCRedist = Join-Path $RedistDir "vc_redist.$Arch.exe"

# ---- the home folder (and its helper programs)
if ($HomeFolder -and $HomeDir -and (Test-Path $HomeDir)) {
   Write-Host "== $HomeFolder`: $HomeDir"
   $HomeOut = Join-Path $Out $HomeFolder
   New-Item -ItemType Directory -Path $HomeOut | Out-Null
   foreach ($d in 'bin', 'lib') {
      $src = Join-Path $HomeDir $d
      if (Test-Path $src) { Copy-Item -Recurse $src $HomeOut }
   }
   $HomeBin = Join-Path $HomeOut 'bin'
   if ((Setting 'WIN_HOME_EXES_NEXT_TO_EXE') -eq 'yes' -and (Test-Path $HomeBin)) {
      Get-ChildItem $HomeBin -Filter *.exe | Copy-Item -Destination $Out
   }
   # arm64: the helper programs' CPU (Windows 10 on ARM runs only arm64 and 32-bit x86 programs;
   # Windows 11 on ARM also x64)
   if ($Arch -eq 'arm64' -and (Test-Path $HomeBin)) {
      foreach ($h in (Get-ChildItem $HomeBin -Filter *.exe)) {
         $hb = [System.IO.File]::ReadAllBytes($h.FullName)
         $hm = [System.BitConverter]::ToUInt16($hb, [System.BitConverter]::ToInt32($hb, 0x3C) + 4)
         $hn = switch ($hm) { 0xAA64 { 'arm64' } 0x8664 { 'x64: Windows 11 on ARM only' } 0x014C { 'x86' } default { 'unknown CPU' } }
         Write-Host "   $($h.Name): $hn"
      }
   }
} elseif ($HomeFolder) {
   Write-Host "== no $HomeFolder bundled (-c DIR$(if ($HomeVariable) { ", or set $HomeVariable" }))"
}

# ---- perl
if ($Perl) {
   if (-not (Test-Path (Join-Path $Perl 'bin\perl.exe'))) { Write-Host "no $Perl\bin\perl.exe"; exit 1 }
   Write-Host "== perl: $Perl"
   if ($Arch -eq 'arm64') {
      $pb = [System.IO.File]::ReadAllBytes((Join-Path $Perl 'bin\perl.exe'))
      $pm = [System.BitConverter]::ToUInt16($pb, [System.BitConverter]::ToInt32($pb, 0x3C) + 4)
      if ($pm -eq 0x8664) { Write-Host "   (perl.exe is x64: runs on Windows 11 on ARM only, not on Windows 10 on ARM)" }
   }
   Copy-Item -Recurse $Perl (Join-Path $Out 'perl')
}

# ---- TLS: Qt 6 uses Windows' Schannel (tls\qschannelbackend.dll)
$TlsDir = Join-Path $Out 'tls'
$Tls = @()
if (Test-Path $TlsDir) { $Tls = Get-ChildItem $TlsDir -Filter *.dll | ForEach-Object { $_.Name } }
Write-Host "== TLS: $(if ($Tls) { $Tls -join ', ' } else { 'none (no HTTPS)' })"

Write-Launcher $Out

# ---- the notes and the licenses (WIN_LICENSES: "source=name.txt" pairs, source relative to the
# source folder)
$Readme = Setting 'README'
if ($Readme -and (Test-Path $Readme)) { Copy-Item $Readme (Join-Path $Out 'README.txt') }
$Licenses = (Setting 'WIN_LICENSES') -split '\s+' | Where-Object { $_ -match '=' }
if ($Licenses) {
   $Lic = Join-Path $Out 'licenses'
   New-Item -ItemType Directory -Path $Lic | Out-Null
   foreach ($pair in $Licenses) {
      $src = $pair.Split('=', 2)[0].Replace('/', '\'); $dst = $pair.Split('=', 2)[1]
      if (Test-Path $src) { Copy-Item $src (Join-Path $Lic $dst) } else { Write-Host "   (no ${src}: licenses\$dst left out)" }
   }
}

$Size = (Get-ChildItem -Recurse $Out | Measure-Object -Property Length -Sum).Sum
Write-Host ("== $Out is ready: {0:N0} MB" -f ($Size / 1MB))

# ---- zip
if ($Zip) {
   $ZipFile = "$Out.zip"
   if (Test-Path $ZipFile) { Remove-Item $ZipFile }
   Compress-Archive -Path $Out -DestinationPath $ZipFile
   Write-Host "== $ZipFile"
}

# ---- installer
if ($Setup) {
   foreach ($v in 'WIN_APP_ID', 'WIN_APP_DIR', 'WIN_PUBLISHER') { if (-not (Setting $v)) { Write-Host "$Conf`: $v is not set (needed for -s)"; exit 1 } }
   $Iscc = (Get-Command ISCC.exe -ErrorAction SilentlyContinue)
   if ($Iscc) { $Iscc = $Iscc.Source }
   # also Inno Setup installed "for me only" (%LOCALAPPDATA%\Programs), Inno Setup 7, and where
   # the registry says
   $IsccTried = @()
   foreach ($v in '6', '7') {
      foreach ($base in ${env:ProgramFiles(x86)}, $env:ProgramFiles, (Join-Path $env:LOCALAPPDATA 'Programs')) {
         if ($base) { $IsccTried += [System.IO.Path]::Combine($base, "Inno Setup $v", 'ISCC.exe') }
      }
      foreach ($hive in 'HKLM:', 'HKCU:') {
         foreach ($key in "$hive\Software\Microsoft\Windows\CurrentVersion\Uninstall\Inno Setup ${v}_is1",
                          "$hive\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\Inno Setup ${v}_is1") {
            $loc = (Get-ItemProperty -Path $key -Name InstallLocation -ErrorAction SilentlyContinue).InstallLocation
            if ($loc) { $IsccTried += [System.IO.Path]::Combine($loc, 'ISCC.exe') }
         }
      }
   }
   foreach ($p in $IsccTried) { if (-not $Iscc -and (Test-Path $p)) { $Iscc = $p } }
   if (-not $Iscc) {
      Write-Host "Inno Setup not found (https://jrsoftware.org/isinfo.php); looked on the PATH and in:"
      $IsccTried | Select-Object -Unique | ForEach-Object { Write-Host "   $_" }
      exit 1
   }
   Write-Host "== Inno Setup: $Iscc"
   $Defs = @( "/DAppVersion=$Version", "/DDistDir=$((Resolve-Path $Out).Path)", "/DSetupBaseName=$SetupName",
              "/DExeName=$ProgName", "/DMyAppId=$(Setting 'WIN_APP_ID')", "/DMyAppName=$(Setting 'APP_NAME')",
              "/DMyAppDir=$(Setting 'WIN_APP_DIR')", "/DMyPublisher=$(Setting 'WIN_PUBLISHER')", "/DArch=$Arch" )
   if (Setting 'WIN_APP_VERNAME') { $Defs += "/DMyAppVerName=$(Setting 'WIN_APP_VERNAME')" }
   $Old = (Setting 'WIN_INSTALL_DELETE') -split '\s+' | Where-Object { $_ }
   for ($i = 0; $i -lt [Math]::Min($Old.Count, 4); $i++) { $Defs += "/DOldFile$($i + 1)=$($Old[$i])" }
   # the installed Visual C++ runtime must be at least the one the exe is built with
   $RedistMinor = 50
   if ((Split-Path $RedistDir.TrimEnd('\') -Leaf) -match '^14\.(\d+)\.') { $RedistMinor = [int]$Matches[1] }
   $Defs += "/DVCRedistMinMinor=$RedistMinor"
   if ($HomeFolder -and (Test-Path (Join-Path $Out $HomeFolder))) {
      $Defs += "/DHomeFolder=$HomeFolder"
      if ($HomeVariable) { $Defs += "/DHomeVariable=$HomeVariable" }
      # up to three file variables, each only if its file is in the package
      $n = 0
      foreach ($fv in $FileVariables) {
         if ($n -ge 3) { Write-Host "   (more than three HOME_FILE_VARIABLES: the installer sets the first three)"; break }
         if (Test-Path (Join-Path (Join-Path $Out $HomeFolder) $fv[1])) {
            $n++
            $Defs += "/DHomeFile${n}Name=$($fv[0])"
            $Defs += "/DHomeFile${n}Path=$($fv[1])"
         }
      }
   }
   if (Test-Path (Join-Path $Out 'perl')) { $Defs += '/DWithPerl' }
   if (Test-Path $VCRedist) { $Defs += "/DVCRedist=$VCRedist" }
   else { Write-Host "== no ${VCRedist}: the installer will not carry vc_redist.$Arch.exe" }
   New-Item -ItemType Directory -Force -Path installer | Out-Null
   & $Iscc @Defs "/O$((Resolve-Path installer).Path)" (Join-Path $PSScriptRoot 'app.iss')
   if ($LASTEXITCODE -ne 0) { Write-Host "ISCC failed"; exit 1 }
   Write-Host "== installer\$SetupName.exe"
}
