@echo off
if /I "%VSCMD_ARG_TGT_ARCH%"=="x64" exit /b 0
set "LULU_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%LULU_VSWHERE%" goto missing
set "LULU_VS="
for /f "usebackq tokens=*" %%v in (`"%LULU_VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "LULU_VS=%%v"
if not defined LULU_VS goto missing
call "%LULU_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
exit /b %errorlevel%
:missing
echo Install Visual Studio 2022 with Desktop development with C++ and the Windows SDK.
exit /b 1
