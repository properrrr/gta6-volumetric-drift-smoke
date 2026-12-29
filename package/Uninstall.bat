@echo off
setlocal DisableDelayedExpansion
echo Close the game before removing the plugin.
set "root=%~1"
if not defined root set /p "root=Enter the game folder or the folder containing vise_core.dll: "
if not defined root goto failed
set "root=%root:"=%"
if not exist "%root%\vise_core.dll" set "root=%root%\bin"
if not exist "%root%\vise_core.dll" goto failed
set "dest=%root%\plugins"
if not exist "%dest%\fumee_drift_proper.asi" goto failed
echo Removing the Proper NoRR plugin.
echo Target file "%dest%\fumee_drift_proper.asi"
choice /M "Move this plugin and its INI to a backup folder"
if errorlevel 2 exit /b 0
if not errorlevel 1 exit /b 0
set "backup=%root%\SmokeBackup-%RANDOM%-%RANDOM%"
mkdir "%backup%" || goto failed
move "%dest%\fumee_drift_proper.asi" "%backup%\" >nul || goto failed
if exist "%dest%\fumee_drift.asi" goto saved
if exist "%dest%\fumee_drift_detour.asi" goto saved
if exist "%dest%\fumee_drift.ini" move "%dest%\fumee_drift.ini" "%backup%\" >nul || goto failed
:saved
echo Saved previous files in "%backup%".
pause
exit /b 0
:failed
echo Could not complete removal. Check your VISE folder, plugin files and permissions.
pause
exit /b 1
