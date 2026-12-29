@echo off
if not defined VCINSTALLDIR (echo Run from a "x64 Native Tools" Visual Studio prompt & exit /b 1)
cd /d %~dp0
if not exist output mkdir output
cl /nologo /std:c++20 /O2 /EHsc /MD /DNOMINMAX /Fooutput\benchmark.obj /Feoutput\benchmark.exe benchmark.cpp d3d12.lib dxgi.lib dxguid.lib
