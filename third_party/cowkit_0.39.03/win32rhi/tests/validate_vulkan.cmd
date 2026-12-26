@echo off
setlocal
pushd "%~dp0..\out" || exit /b 1
if not exist rhi_smoke.exe (
    echo Run tests\run_rhi.cmd successfully first.
    popd
    exit /b 1
)
set "sdk=C:\VulkanSDK\1.4.363.0"
if defined VULKAN_SDK set "sdk=%VULKAN_SDK%"
if not exist "%sdk%\Bin\VkLayer_khronos_validation.json" set "sdk=C:\VulkanSDK\1.4.363.0"
if not exist "%sdk%\Bin\VkLayer_khronos_validation.json" (
    echo Missing x64 Khronos validation layer manifest.
    popd
    exit /b 2
)
set "VK_LAYER_PATH=%sdk%\Bin"
set "VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation"
set "VK_LOADER_DEBUG=layer,error,warn"
set "VK_KHRONOS_VALIDATION_VALIDATE_SYNC=true"
rhi_smoke.exe vulkan >vulkan_validation.log 2>&1
set "rc=%errorlevel%"
type vulkan_validation.log
findstr /i /c:"Validation Error" /c:"VUID-" /c:"SYNC-HAZARD" vulkan_validation.log >nul
if not errorlevel 1 set "rc=1"
findstr /i /c:"Insert instance layer" vulkan_validation.log | findstr /i /c:"VK_LAYER_KHRONOS_validation" >nul
if errorlevel 1 (
    echo Cannot confirm Khronos instance layer insertion.
    set "rc=1"
)
findstr /i /c:"Inserted device layer" vulkan_validation.log | findstr /i /c:"VK_LAYER_KHRONOS_validation" >nul
if errorlevel 1 (
    echo Cannot confirm Khronos device layer insertion.
    set "rc=1"
)
if "%rc%"=="0" echo Vulkan validation PASS - review warnings in vulkan_validation.log
popd
exit /b %rc%
