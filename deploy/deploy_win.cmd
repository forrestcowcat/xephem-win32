@echo off
rem requested by Forrest Cowcat: the folders to give away; see deploy_win.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0deploy_win.ps1" %*
