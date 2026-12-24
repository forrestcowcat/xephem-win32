@echo off
rem [patched] 10, requested by Forrest Cowcat: run.sh for Windows -- start the freshly built
rem build\xephem.exe with the data in this tree.  Qt's bin folder must be on PATH (or run
rem windeployqt on build\xephem.exe once).
rem [patched] 13: the data folder is given through TELHOME (XEphem looks at TELHOME/xephem before
rem the ShareDir resource), so each unpacked version uses its own data and %USERPROFILE%\.xephem\XEphem
rem is left alone.  12 wrote ShareDir there once and a newer tree kept using the older one's data.
setlocal
set "here=%~dp0"
set "here=%here:~0,-1%"
set "TELHOME=%here:\=/%/GUI"
"%here%\build\xephem.exe" %*
