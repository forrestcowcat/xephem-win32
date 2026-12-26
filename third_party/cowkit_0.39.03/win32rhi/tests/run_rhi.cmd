@echo off
setlocal
pushd "%~dp0.." || exit /b 1
set "rc=0"
set "vkflags="
set "sdk=C:\VulkanSDK\1.4.363.0"
if defined VULKAN_SDK set "sdk=%VULKAN_SDK%"
if not exist "%sdk%\Include\vulkan\vulkan_core.h" set "sdk=C:\VulkanSDK\1.4.363.0"
if not exist "%sdk%\Include\vulkan\vulkan_core.h" set "sdk="
if defined sdk if not exist "%sdk%\Include\vulkan\vulkan_win32.h" set "sdk="
if /i "%~1"=="bundled" set "sdk="
if defined sdk (
    set "INCLUDE=%sdk%\Include;%INCLUDE%"
    set "vkflags=/DCOWKIT_USE_VULKAN_SDK=1"
)
if not exist out mkdir out
pushd out || (popd & exit /b 1)
if exist rhi_run.log del rhi_run.log
if exist rhi_smoke.exe del rhi_smoke.exe
if defined sdk (
    >rhi_build.log echo Vulkan headers: "%sdk%\Include"
) else (
    >rhi_build.log echo Vulkan headers: bundled
)
cl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX ..\tests\contract.cpp /Fe:contract.exe >>rhi_build.log 2>&1
if errorlevel 1 goto failed
cl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX %vkflags% ..\tests\rhi_smoke.cpp ..\win32rhi.cpp ..\d3d9\rhi_d3d9.cpp ..\d3d11\rhi_d3d11.cpp ..\d3d12\rhi_d3d12.cpp ..\opengl\rhi_opengl.cpp ..\vulkan\rhi_vulkan.cpp ..\gles\rhi_gles.cpp user32.lib gdi32.lib /Fe:rhi_smoke.exe >>rhi_build.log 2>&1
if errorlevel 1 goto failed
contract.exe >rhi_run.log 2>&1
if errorlevel 1 set "rc=1"
call :check opengl auto
call :check opengl 3.3
call :check opengl 2.1
call :check d3d9 auto
call :check d3d11 auto
call :check d3d12 auto
call :check vulkan auto
call :check gles auto
rem [patched] CowKit 0.37.38, requested by Forrest Cowcat: the Look (FXAA, HDR) of the Direct3D 11 presenter
cl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX %vkflags% ..\tests\rhi_look.cpp ..\win32rhi.cpp ..\d3d9\rhi_d3d9.cpp ..\d3d11\rhi_d3d11.cpp ..\d3d12\rhi_d3d12.cpp ..\opengl\rhi_opengl.cpp ..\vulkan\rhi_vulkan.cpp ..\gles\rhi_gles.cpp user32.lib gdi32.lib /Fe:rhi_look.exe >>rhi_build.log 2>&1
if errorlevel 1 goto failed
echo Testing the look >>rhi_run.log
rhi_look.exe >>rhi_run.log 2>&1
if errorlevel 1 set "rc=1"
goto done
:check
set "COWKIT_GL_VERSION=%2"
echo Testing %1 %2 >>rhi_run.log
rhi_smoke.exe %1 >>rhi_run.log 2>&1
if errorlevel 1 set "rc=1"
exit /b 0
:failed
set "rc=1"
:done
type rhi_build.log
if exist rhi_run.log type rhi_run.log
popd
popd
exit /b %rc%
