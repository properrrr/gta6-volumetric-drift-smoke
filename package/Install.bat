@echo off
setlocal DisableDelayedExpansion
title Volumetric Drift Smoke - Proper NoRR
cd /d "%~dp0"
echo Close the game before installing.
if not exist "plugins\fumee_drift_proper.asi" goto missing
if not exist "plugins\fumee_drift.ini" goto missing
set "root=%~1"
if not defined root set /p "root=Enter the game folder or the folder containing vise_core.dll: "
if not defined root goto failed
set "root=%root:"=%"
if not exist "%root%\vise_core.dll" set "root=%root%\bin"
if not exist "%root%\vise_core.dll" goto failed
set "dest=%root%\plugins"
if not exist "%dest%" mkdir "%dest%" || goto failed
if exist "%dest%\fumee_drift.asi" goto backup
if exist "%dest%\fumee_drift_detour.asi" goto backup
if exist "%dest%\fumee_drift_proper.asi" goto backup
if exist "%dest%\fumee_drift.ini" goto backup
copy /y "plugins\fumee_drift.ini" "%dest%\" >nul || goto failed
copy /y "plugins\fumee_drift_proper.asi" "%dest%\" >nul || goto failed
fc /b "plugins\fumee_drift_proper.asi" "%dest%\fumee_drift_proper.asi" >nul || goto failed
echo Installed in "%dest%". Enable DLSS. Ray Reconstruction is optional.
pause
exit /b 0
:backup
echo Move any earlier fumee_drift ASI and INI files outside plugins before installing.
goto stop
:missing
echo Download the packaged release ZIP. Source archives omit the ASI.
goto stop
:failed
echo Installation failed. Check the VISE folder and file permissions.
:stop
pause
exit /b 1
