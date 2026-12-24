@echo off
rem CowKit MIT, requested by Forrest Cowcat, 0.37.32.00
setlocal
pushd "%~dp0..\.." || exit /b 1
call :check opengl
set "rc=%errorlevel%"
call :check d3d9
if errorlevel 1 set "rc=1"
popd
exit /b %rc%

:check
cl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX win32rhi\tests\%1_smoke.cpp win32rhi\%1\rhi_%1.cpp user32.lib gdi32.lib /Fe:%1_smoke.exe > %1_build.log 2>&1
if errorlevel 1 (
    type %1_build.log
    exit /b 1
)
type %1_build.log
%1_smoke.exe > %1_run.log 2>&1
set "result=%errorlevel%"
type %1_run.log
exit /b %result%
