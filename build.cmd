@echo off
setlocal
cd /d "%~dp0"
for /f "tokens=*" %%i in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VS=%%i"
if not defined VS exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
if not exist release mkdir release
set "TMP=%CD%\build"
set "TEMP=%TMP%"
set opts=/nologo /std:c++20 /utf-8 /EHsc /DUNICODE /D_UNICODE /MT /O1 /Gy /Gw /W3 /wd4244 /wd4267 /wd4191
set libs=user32.lib shell32.lib gdi32.lib comctl32.lib gdiplus.lib advapi32.lib ole32.lib oleaut32.lib wbemuuid.lib comdlg32.lib psapi.lib dxgi.lib pdh.lib powrprof.lib iphlpapi.lib dwmapi.lib shcore.lib
if "%1"=="check" (cl %opts% /Zs src\main.cpp & exit /b)
if "%1"=="smoke" (cl %opts% tests\smoke.cpp /Fobuild\smoke.obj /Febuild\smoke.exe /link %libs% & exit /b)
if "%1"=="mem" (cl %opts% tests\mem.cpp /Fobuild\mem.obj /Febuild\mem.exe /link %libs% & exit /b)
if "%1"=="tests" (cl %opts% tests\tests.cpp /Fobuild\tests.obj /Febuild\tests.exe /link /MANIFEST:EMBED %libs% d3d11.lib & exit /b)
rc /nologo /fo build\app.res resources\app.rc || exit /b 1
cl %opts% /GL src\main.cpp /Fobuild\app.obj /Ferelease\RakoPerformanceMonitor.exe /link /MANIFEST:EMBED /LTCG /OPT:ICF /OPT:REF /SUBSYSTEM:WINDOWS %libs% build\app.res
