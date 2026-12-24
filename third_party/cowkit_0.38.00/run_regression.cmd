@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "rc=0"
call cowkit_posix\tests\run_prelude.cmd
if errorlevel 1 set "rc=1"
call win32rhi\tests\run_rhi.cmd
if errorlevel 1 (
    set "rc=1"
) else (
    call win32rhi\tests\validate_vulkan.cmd
    if errorlevel 1 set "rc=1"
)
popd
if "%rc%"=="0" (echo CowKit regression PASS) else (echo CowKit regression FAILED - see logs)
exit /b %rc%
