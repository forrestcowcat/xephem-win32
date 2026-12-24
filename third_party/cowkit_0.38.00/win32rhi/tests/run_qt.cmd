@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~1"=="5" goto valid
if "%~1"=="6" goto valid
echo Usage: call win32rhi\tests\run_qt.cmd 5 or 6 [Qt kit directory]
exit /b 2
:valid
set "major=%~1"
set "kit=%~2"
if not defined kit if "%major%"=="6" set "kit=%QT6_ROOT%"
if not defined kit if "%major%"=="5" set "kit=%QT5_ROOT%"
if not defined kit if exist "C:\Qt\6.12.0\msvc2022_64\lib\cmake\Qt%major%\Qt%major%Config.cmake" set "kit=C:\Qt\6.12.0\msvc2022_64"
if not defined kit for /d %%V in ("C:\Qt\%major%.*") do for /d %%K in ("%%~fV\msvc*_64") do if exist "%%~fK\lib\cmake\Qt%major%\Qt%major%Config.cmake" set "kit=%%~fK"
if not defined kit goto missing
if not exist "%kit%\lib\cmake\Qt%major%\Qt%major%Config.cmake" goto missing
where cl >nul 2>&1 || (echo Use the x64 Native Tools prompt. & exit /b 2)
where ninja >nul 2>&1 || (echo Ninja not found. & exit /b 2)
pushd "%~dp0.." || exit /b 1
set "b=out-qt%major%"
if not exist "%b%" mkdir "%b%"
set "PATH=%kit%\bin;%PATH%"
set "QT_PLUGIN_PATH=%kit%\plugins"
set "QT_QPA_PLATFORM_PLUGIN_PATH=%kit%\plugins\platforms"
set "QT_QPA_PLATFORM=windows"
if exist "%b%\test.log" del "%b%\test.log"
echo Using Qt %major% from "%kit%"
cmake -S . -B "%b%" -G Ninja -DCMAKE_CXX_COMPILER=cl -DCMAKE_BUILD_TYPE=Release -DCOWKIT_WIN32RHI_QT=ON -DCOWKIT_WIN32RHI_QT_EXAMPLES=ON -DCOWKIT_QT_MAJOR=%major% -DBUILD_TESTING=ON "-DCMAKE_PREFIX_PATH=%kit%" "-DQt%major%_DIR=%kit%\lib\cmake\Qt%major%" >"%b%\configure.log" 2>&1
if errorlevel 1 goto configure_failed
cmake --build "%b%" --target rhi_qt_demo rhi_qt_smoke rhi_qt_contract >"%b%\build.log" 2>&1
if errorlevel 1 goto build_failed
echo Keep the test windows visible.
pushd "%b%" || goto failed
ctest -C Release -R "^qt_adapter_" -V --output-on-failure >test.log 2>&1
set "rc=%errorlevel%"
type test.log
popd
if not "%rc%"=="0" goto failed
echo Qt %major% adapter PASS
if /i "%~3"=="demo" "%b%\bin\Release\rhi_qt_demo.exe"
popd
exit /b 0
:configure_failed
type "%b%\configure.log"
goto failed
:build_failed
type "%b%\build.log"
:failed
echo Check win32rhi\%b% logs.
popd
exit /b 1
:missing
echo Qt %major% kit missing. Set QT%major%_ROOT or pass the MSVC x64 kit as argument 2.
exit /b 2
