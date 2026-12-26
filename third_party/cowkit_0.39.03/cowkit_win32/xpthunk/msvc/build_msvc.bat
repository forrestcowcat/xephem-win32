@echo off
rem CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
rem ORCID: https://orcid.org/0000-0001-6239-5720
rem build_msvc.bat -- cowkit_win32/xpthunk with MSVC, without CMake (cowkit 0.16.16, requested by
rem Forrest Cowcat): builds xpthunk_msvc.lib and the two test programs, runs each test twice (Windows'
rem own functions, then cowkit's fallbacks), and saves the test exe's import table.
rem CowKit 0.23.6: also builds cowkit_win32\versionhelpers_sp (the service-pack check at the entry
rem point) and its two test programs (console and GUI) and runs them.
rem
rem Run it in Visual Studio's "x86 Native Tools Command Prompt" (the XP build, 32-bit) or
rem "x64 Native Tools Command Prompt" (the Vista / 7 build, 64-bit):
rem    cd cowkit_0.16.16\cowkit_win32\xpthunk\msvc
rem    build_msvc.bat
rem It writes, in a folder named after the architecture (x86 or x64):
rem    build.log    every compiler / assembler / linker message (warnings are not hidden)
rem    tests.log    the four test runs, then the two versionhelpers_sp runs; each should end
rem                 with "all ok" (the GUI one prints nothing: its exit code is checked)
rem    imports.txt  dumpbin /imports of xpthunk_qt6_test.exe and xpthunk_test.exe (send it back:
rem                 it shows what MSVC's static C runtime imports, for the XP check)
rem Exit code: 0 when everything built and all six runs passed.
rem
rem Using it in a program: link xpthunk_msvc.lib with /WHOLEARCHIVE:xpthunk_msvc.lib (so every
rem slot is in, before the import libraries), the static runtime (/MT), and for XP
rem /SUBSYSTEM:WINDOWS,5.01 (x86).  See ..\README.md, "MSVC".
setlocal
set ARCH=%VSCMD_ARG_TGT_ARCH%
if "%ARCH%"=="" (
   echo build_msvc.bat: run this in a Visual Studio "Native Tools Command Prompt"
   exit /b 1
)
if /I "%ARCH%"=="x86" goto arch_x86
if /I "%ARCH%"=="x64" goto arch_x64
echo build_msvc.bat: %ARCH% is not built here (x86 for XP, x64 for Vista / 7)
exit /b 1
:arch_x86
set ASMTOOL=ml /nologo /safeseh /c
set ASMFILE=xpthunk_slots_x86.asm
set SUBSYS=5.01
goto arch_done
:arch_x64
set ASMTOOL=ml64 /nologo /c
set ASMFILE=xpthunk_slots_x64.asm
set SUBSYS=5.02
:arch_done

if exist %ARCH% rmdir /s /q %ARCH%
mkdir %ARCH%
mkdir %ARCH%\lib
mkdir %ARCH%\test
set LOG=%ARCH%\build.log

where python >nul 2>&1
if errorlevel 1 (
   echo == gen_slots.py --check: skipped, no python on the PATH >> %LOG%
) else (
   echo == gen_slots.py --check >> %LOG%
   python gen_slots.py --check >> %LOG% 2>&1
   if errorlevel 1 goto failed
)

echo == C++ >> %LOG%
cl /nologo /c /O2 /W4 /utf-8 /Zl /GR- /EHs-c- /Zc:threadSafeInit- /MT ..\src\*.cpp /Fo%ARCH%\lib\ >> %LOG% 2>&1
if errorlevel 1 goto failed
echo == MASM >> %LOG%
%ASMTOOL% /Fo%ARCH%\lib\xpthunk_slots.obj %ASMFILE% >> %LOG% 2>&1
if errorlevel 1 goto failed
echo == lib >> %LOG%
lib /nologo /out:%ARCH%\xpthunk_msvc.lib %ARCH%\lib\*.obj >> %LOG% 2>&1
if errorlevel 1 goto failed

for %%t in (xpthunk_test xpthunk_qt6_test) do (
   echo == %%t >> %LOG%
   rem (0.23.7) %%t*.cpp: xpthunk_qt6_test is xpthunk_qt6_test.cpp + xpthunk_qt6_test_win8.cpp
   cl /nologo /O2 /W4 /utf-8 /EHsc /MT ..\test\%%t*.cpp /Fo%ARCH%\test\ /Fe%ARCH%\%%t.exe /link /WHOLEARCHIVE:%ARCH%\xpthunk_msvc.lib /SUBSYSTEM:CONSOLE,%SUBSYS% shell32.lib ole32.lib iphlpapi.lib dwmapi.lib psapi.lib user32.lib >> %LOG% 2>&1
   if errorlevel 1 goto failed
)

echo == versionhelpers_sp (CowKit 0.23.6) >> %LOG%
mkdir %ARCH%\sp
cl /nologo /c /O2 /W4 /utf-8 /Zl /GR- /EHs-c- /GS- /MT /I..\..\.. ..\..\versionhelpers_sp.cpp ..\..\versionhelpers_sp_main.cpp ..\..\versionhelpers_sp_winmain.cpp /Fo%ARCH%\sp\ >> %LOG% 2>&1
if errorlevel 1 goto failed
lib /nologo /out:%ARCH%\versionhelpers_sp.lib %ARCH%\sp\versionhelpers_sp.obj %ARCH%\sp\versionhelpers_sp_main.obj %ARCH%\sp\versionhelpers_sp_winmain.obj >> %LOG% 2>&1
if errorlevel 1 goto failed
cl /nologo /O2 /W4 /utf-8 /EHsc /MT /I..\..\.. ..\..\tests\versionhelpers_sp_entry_test.cpp /Fo%ARCH%\sp\console_ /Fe%ARCH%\sp_entry_test_console.exe /link %ARCH%\versionhelpers_sp.lib /ENTRY:cowkitServicePackMainEntry /SUBSYSTEM:CONSOLE,%SUBSYS% >> %LOG% 2>&1
if errorlevel 1 goto failed
cl /nologo /O2 /W4 /utf-8 /EHsc /MT /DCOWKIT_SP_TEST_GUI /I..\..\.. ..\..\tests\versionhelpers_sp_entry_test.cpp /Fo%ARCH%\sp\gui_ /Fe%ARCH%\sp_entry_test_gui.exe /link %ARCH%\versionhelpers_sp.lib /ENTRY:cowkitServicePackWinMainEntry /SUBSYSTEM:WINDOWS,%SUBSYS% user32.lib >> %LOG% 2>&1
if errorlevel 1 goto failed

dumpbin /nologo /imports %ARCH%\xpthunk_qt6_test.exe %ARCH%\xpthunk_test.exe > %ARCH%\imports.txt

set FAILED=0
set TESTLOG=%ARCH%\tests.log
type nul > %TESTLOG%
set COWKIT_XPTHUNK_FALLBACK=
call :run xpthunk_test "Windows' own functions"
call :run xpthunk_qt6_test "Windows' own functions"
set COWKIT_XPTHUNK_FALLBACK=1
call :run xpthunk_test "cowkit's fallbacks"
call :run xpthunk_qt6_test "cowkit's fallbacks"
set COWKIT_XPTHUNK_FALLBACK=
call :run sp_entry_test_console "the service-pack check at the entry point, console"
echo ===== sp_entry_test_gui (the service-pack check at the entry point, GUI: exit code only) >> %TESTLOG%
start "" /wait %ARCH%\sp_entry_test_gui.exe
if errorlevel 1 (
   set /a FAILED+=1
   echo FAILED: sp_entry_test_gui, exit code not 0 ^(it is the number of failed checks^) >> %TESTLOG%
   echo FAILED: sp_entry_test_gui
) else (
   echo ok: exit code 0 >> %TESTLOG%
   echo ok: sp_entry_test_gui
)
echo.
echo built: %ARCH%\xpthunk_msvc.lib, %ARCH%\versionhelpers_sp.lib; logs: %LOG%, %TESTLOG%, %ARCH%\imports.txt
if %FAILED%==0 (
   echo all six test runs: all ok
   exit /b 0
)
echo %FAILED% test run(s) failed: see %TESTLOG%
exit /b 1

:run
echo ===== %1 (%~2) >> %TESTLOG%
%ARCH%\%1.exe >> %TESTLOG% 2>&1
if errorlevel 1 (
   set /a FAILED+=1
   echo FAILED: %1 with %~2
) else (
   echo ok: %1 with %~2
)
exit /b 0

:failed
echo build_msvc.bat: the build stopped; see %LOG%
type %LOG%
exit /b 1
