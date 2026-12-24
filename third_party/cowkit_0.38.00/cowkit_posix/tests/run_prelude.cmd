@echo off
setlocal
pushd "%~dp0.." || exit /b 1
if not exist out mkdir out
pushd out || (popd & exit /b 1)
if exist prelude_run.log del prelude_run.log
cl /nologo /EHsc /std:c++17 /utf-8 /W4 /DCOWKIT_PRELUDE_TEST /I..\prelude\include ..\tests\prelude_regression.cpp ..\prelude\src\posix_win32_compat.cpp ..\prelude\src\posix_files_compat.cpp ws2_32.lib /Fe:prelude_regression.exe >prelude_build.log 2>&1
if errorlevel 1 goto fail
type prelude_build.log
prelude_regression.exe >prelude_run.log 2>&1
set "rc=%errorlevel%"
type prelude_run.log
goto done
:fail
type prelude_build.log
set "rc=1"
:done
popd
popd
exit /b %rc%
