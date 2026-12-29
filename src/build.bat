@echo off
if not defined VCINSTALLDIR (echo Run from a "x64 Native Tools" Visual Studio prompt & exit /b 1)
cd /d %~dp0
if not defined VISE_SDK (echo Set VISE_SDK to the VISE SDK include directory & exit /b 1)
if not exist output mkdir output
rc /nologo /fo output\version.res version.rc || exit /b 1
set INC=/I "%VISE_SDK%"
if not exist output\mh mkdir output\mh
cl /nologo /c /O2 /MT /Fooutput\mh\ minhook\src\buffer.c minhook\src\hook.c minhook\src\trampoline.c minhook\src\hde\hde64.c || exit /b 1
cl /nologo /std:c++20 /O2 /EHa /MT /LD /DNOMINMAX /DWIN32_LEAN_AND_MEAN %INC% /Fooutput\module.obj /Feoutput\fumee_drift_proper.asi module.cpp output\version.res output\mh\*.obj dxguid.lib user32.lib || exit /b 1
if /i not "%~1"=="tests" exit /b 0
cl /nologo /std:c++20 /O2 /EHa /MT /LD /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DFUMEE_ATTENTE=2 %INC% /Fooutput\module2.obj /Feoutput\fumee_drift_detour.asi module.cpp output\version.res output\mh\*.obj dxguid.lib user32.lib || exit /b 1
cl /nologo /O2 /MT /LD /Fooutput\mock_ngx.obj /Feoutput\_nvngx.dll mock_ngx.cpp || exit /b 1
cl /nologo /std:c++20 /O2 /EHsc /MT /DNOMINMAX %INC% /Fooutput\mock_game.obj /Feoutput\mock_game.exe mock_game.cpp d3d12.lib dxgi.lib dxguid.lib || exit /b 1
