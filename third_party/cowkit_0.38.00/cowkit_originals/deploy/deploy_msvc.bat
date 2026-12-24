@echo off
rem deploy_msvc.bat -- CowKit 0.16.9: runs deploy_msvc.ps1 (next to it) with the same options:
rem deploy_msvc.bat -h   (from the Consed Qt port's deploy_msvc.bat, 29.0.5.03)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0deploy_msvc.ps1" %*