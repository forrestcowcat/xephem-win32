; app.iss -- CowKit 0.16.9 (requested by Forrest Cowcat): Inno Setup 6 script for the folder
; deploy_msvc.ps1 makes; deploy_msvc.ps1 -s runs it with the program's settings from deploy.conf.
; Written anew from the Consed Qt port's consed.iss (29.0.5.01 to 29.2.5.64); what was Consed's
; comes in as defines.  By hand:
;
;   ISCC /DAppVersion=1.0.0 /DDistDir=C:\...\myapp-1.0.0-win_amd64 /DExeName=myapp
;        /DMyAppId={{...GUID...} /DMyAppName="My App" /DMyAppDir=MyApp /DMyPublisher="..." app.iss
;
; Defines (deploy_msvc.ps1 passes them):
;   AppVersion, DistDir, SetupBaseName, ExeName     the version, the folder, the installer's name,
;                                                   the program (without .exe)
;   MyAppId, MyAppName, MyAppDir, MyPublisher       WIN_APP_ID ({{GUID}: one per program; the same
;                                                   AppId replaces an older install), APP_NAME,
;                                                   WIN_APP_DIR (under Program Files), WIN_PUBLISHER
;   MyAppVerName                                    WIN_APP_VERNAME (optional: what follows the
;                                                   name and version in Windows' list of programs)
;   Arch                                            x64 or arm64 (the exe's CPU; arm64 installs on
;                                                   Windows on ARM only)
;   VCRedist, VCRedistMinMinor                      vc_redist.<arch>.exe to carry, and the oldest
;                                                   runtime (14.<minor>) that does not need it
;   HomeFolder, HomeVariable                        the home folder: installed to
;                                                   %LOCALAPPDATA%\<HomeFolder> (a master copy stays
;                                                   in {app} for other accounts), the variable set,
;                                                   its bin on the PATH (a task the user can untick)
;   HomeFile1Name / HomeFile1Path (to 3)            file variables (relative to the home folder);
;                                                   their files are not overwritten on an upgrade
;                                                   (the user may have edited them)
;   WithPerl                                        perl\bin on the PATH (a task)
;   OldFile1 .. OldFile4                            files an older version left in {app}, removed
; Per user (no administrator) unless the user picks "install for all users"; the environment
; values name %LOCALAPPDATA% unexpanded (REG_EXPAND_SZ), so that in an all-users install each
; account gets its own folder.
;
; CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
; 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720

#ifndef AppVersion
  #error AppVersion is not defined (deploy_msvc.ps1 -s defines it)
#endif
#ifndef DistDir
  #error DistDir is not defined
#endif
#ifndef ExeName
  #error ExeName is not defined
#endif
#ifndef MyAppId
  #error MyAppId is not defined (WIN_APP_ID in deploy.conf)
#endif
#ifndef MyAppName
  #error MyAppName is not defined
#endif
#ifndef MyAppDir
  #error MyAppDir is not defined (WIN_APP_DIR in deploy.conf)
#endif
#ifndef MyPublisher
  #error MyPublisher is not defined (WIN_PUBLISHER in deploy.conf)
#endif
#ifndef VCRedistMinMinor
  #define VCRedistMinMinor "50"
#endif
#ifndef Arch
  #define Arch "x64"
#endif
#if Arch == "arm64"
  #define InnoArch "arm64"
#else
  #define InnoArch "x64compatible"
#endif
#define VCRedistName "vc_redist." + Arch + ".exe"
#ifndef SetupBaseName
  #define SetupBaseName ExeName + "-" + AppVersion + "-setup"
#endif
#ifdef HomeVariable
  #define HomeVarText ", set " + HomeVariable
#else
  #define HomeVarText ""
#endif
; the home folder's files that are the user's (not overwritten on an upgrade)
#define HomeExcludes ""
#ifdef HomeFile1Path
  #define HomeExcludes HomeFile1Path
#endif
#ifdef HomeFile2Path
  #define HomeExcludes HomeExcludes + "," + HomeFile2Path
#endif
#ifdef HomeFile3Path
  #define HomeExcludes HomeExcludes + "," + HomeFile3Path
#endif

[Setup]
AppId={#MyAppId}
AppName={#MyAppName}
AppVersion={#AppVersion}
#ifdef MyAppVerName
AppVerName={#MyAppName} {#AppVersion} {#MyAppVerName}
#endif
AppPublisher={#MyPublisher}
DefaultDirName={autopf}\{#MyAppDir}
DefaultGroupName={#MyAppName}
OutputBaseFilename={#SetupBaseName}
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed={#InnoArch}
ArchitecturesInstallIn64BitMode={#InnoArch}
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ChangesEnvironment=yes
UninstallDisplayIcon={app}\{#ExeName}.exe
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"
#ifdef HomeFolder
Name: "apphome"; Description: "Install {#HomeFolder} to %LOCALAPPDATA%\{#HomeFolder}{#HomeVarText}, add its bin to the PATH"; GroupDescription: "Environment:"
#endif
#ifdef WithPerl
Name: "perlpath"; Description: "Add the bundled perl to the PATH"; GroupDescription: "Environment:"
#endif

#ifdef OldFile1
[InstallDelete]
Type: files; Name: "{app}\{#OldFile1}"
  #ifdef OldFile2
Type: files; Name: "{app}\{#OldFile2}"
  #endif
  #ifdef OldFile3
Type: files; Name: "{app}\{#OldFile3}"
  #endif
  #ifdef OldFile4
Type: files; Name: "{app}\{#OldFile4}"
  #endif
#endif

#ifdef HomeFolder
[UninstallDelete]
; the profile copy goes too (a user-edited file should be saved first)
Type: filesandordirs; Name: "{localappdata}\{#HomeFolder}"; Tasks: apphome
#endif

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
#ifdef HomeFolder
; the installing user's copy in the profile; the file variables' files only if not there yet
Source: "{#DistDir}\{#HomeFolder}\*"; DestDir: "{localappdata}\{#HomeFolder}"; Excludes: "{#HomeExcludes}"; Flags: ignoreversion recursesubdirs createallsubdirs; Tasks: apphome
  #ifdef HomeFile1Path
Source: "{#DistDir}\{#HomeFolder}\{#HomeFile1Path}"; DestDir: "{localappdata}\{#HomeFolder}\{#ExtractFilePath(HomeFile1Path)}"; Flags: onlyifdoesntexist; Tasks: apphome
  #endif
  #ifdef HomeFile2Path
Source: "{#DistDir}\{#HomeFolder}\{#HomeFile2Path}"; DestDir: "{localappdata}\{#HomeFolder}\{#ExtractFilePath(HomeFile2Path)}"; Flags: onlyifdoesntexist; Tasks: apphome
  #endif
  #ifdef HomeFile3Path
Source: "{#DistDir}\{#HomeFolder}\{#HomeFile3Path}"; DestDir: "{localappdata}\{#HomeFolder}\{#ExtractFilePath(HomeFile3Path)}"; Flags: onlyifdoesntexist; Tasks: apphome
  #endif
#endif
#ifdef VCRedist
Source: "{#VCRedist}"; DestDir: "{tmp}"; DestName: "{#VCRedistName}"; Flags: deleteafterinstall
#endif

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#ExeName}.exe"; WorkingDir: "{userdocs}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#ExeName}.exe"; WorkingDir: "{userdocs}"; Tasks: desktopicon

[Registry]
; per user: HKCU\Environment; for all users (admin): HKLM ... Session Manager\Environment
#ifdef HomeFolder
  #ifdef HomeVariable
Root: HKA; Subkey: "{code:EnvKey}"; ValueType: expandsz; ValueName: "{#HomeVariable}"; ValueData: "%LOCALAPPDATA%\{#HomeFolder}"; Flags: uninsdeletevalue; Tasks: apphome
  #endif
Root: HKA; Subkey: "{code:EnvKey}"; ValueType: expandsz; ValueName: "Path"; ValueData: "{olddata};%LOCALAPPDATA%\{#HomeFolder}\bin"; Check: NeedsAddPath('%LOCALAPPDATA%\{#HomeFolder}\bin'); Tasks: apphome
  #ifdef HomeFile1Name
Root: HKA; Subkey: "{code:EnvKey}"; ValueType: expandsz; ValueName: "{#HomeFile1Name}"; ValueData: "%LOCALAPPDATA%\{#HomeFolder}\{#HomeFile1Path}"; Flags: uninsdeletevalue; Tasks: apphome
  #endif
  #ifdef HomeFile2Name
Root: HKA; Subkey: "{code:EnvKey}"; ValueType: expandsz; ValueName: "{#HomeFile2Name}"; ValueData: "%LOCALAPPDATA%\{#HomeFolder}\{#HomeFile2Path}"; Flags: uninsdeletevalue; Tasks: apphome
  #endif
  #ifdef HomeFile3Name
Root: HKA; Subkey: "{code:EnvKey}"; ValueType: expandsz; ValueName: "{#HomeFile3Name}"; ValueData: "%LOCALAPPDATA%\{#HomeFolder}\{#HomeFile3Path}"; Flags: uninsdeletevalue; Tasks: apphome
  #endif
#endif
#ifdef WithPerl
Root: HKA; Subkey: "{code:EnvKey}"; ValueType: expandsz; ValueName: "Path"; ValueData: "{olddata};{app}\perl\bin"; Check: NeedsAddPath(ExpandConstant('{app}\perl\bin')); Tasks: perlpath
#endif

[Run]
#ifdef VCRedist
; shellexec: vc_redist needs administrator rights, and only ShellExecute asks Windows for them
Filename: "{tmp}\{#VCRedistName}"; Parameters: "/install /quiet /norestart"; StatusMsg: "Installing the Microsoft Visual C++ runtime..."; Check: VCRedistNeeded; Flags: shellexec waituntilterminated
#endif
Filename: "{app}\{#ExeName}.exe"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent

[Code]
#ifdef VCRedist
// the Visual C++ runtime the program is built against: installed, and at least 14.<minor>
function VCRedistNeeded: Boolean;
var
  Installed, Major, Minor: Cardinal;
  Key: String;
begin
  Key := 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\{#Arch}';
  Result := True;
  if RegQueryDWordValue(HKLM64, Key, 'Installed', Installed) and (Installed = 1) and
     RegQueryDWordValue(HKLM64, Key, 'Major', Major) and
     RegQueryDWordValue(HKLM64, Key, 'Minor', Minor) then
    Result := (Major < 14) or ((Major = 14) and (Minor < {#VCRedistMinMinor}));
end;
#endif

function EnvKey(Param: String): String;
begin
  if IsAdminInstallMode then
    Result := 'SYSTEM\CurrentControlSet\Control\Session Manager\Environment'
  else
    Result := 'Environment';
end;

function EnvRoot: Integer;
begin
  if IsAdminInstallMode then
    Result := HKEY_LOCAL_MACHINE
  else
    Result := HKEY_CURRENT_USER;
end;

function NeedsAddPath(Dir: String): Boolean;
var
  OrigPath: String;
begin
  if not RegQueryStringValue(EnvRoot, EnvKey(''), 'Path', OrigPath) then
  begin
    Result := True;
    exit;
  end;
  Result := Pos(';' + Uppercase(Dir) + ';', ';' + Uppercase(OrigPath) + ';') = 0;
end;

// the uninstaller takes what it added out of the PATH again
procedure RemoveFromPath(Dir: String);
var
  OrigPath: String;
  P: Integer;
begin
  if not RegQueryStringValue(EnvRoot, EnvKey(''), 'Path', OrigPath) then exit;
  P := Pos(';' + Uppercase(Dir), Uppercase(OrigPath));
  if P > 0 then
  begin
    Delete(OrigPath, P, Length(Dir) + 1);
    RegWriteExpandStringValue(EnvRoot, EnvKey(''), 'Path', OrigPath);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep <> usUninstall then exit;
  RemoveFromPath(ExpandConstant('{app}\perl\bin'));
#ifdef HomeFolder
  RemoveFromPath('%LOCALAPPDATA%\{#HomeFolder}\bin');
  RemoveFromPath(ExpandConstant('{app}\{#HomeFolder}\bin'));
#endif
end;
