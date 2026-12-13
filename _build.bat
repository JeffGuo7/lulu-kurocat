@echo off
setlocal
call "%~dp0windows\msvc-env.cmd" || exit /b 1
cd /d "%~dp0windows"
call build.bat || exit /b 1
if not exist "..\Lulu" mkdir "..\Lulu"
copy /Y KuroCat.exe "..\Lulu\Lulu.exe" >nul || exit /b 1
copy /Y "..\LICENSE" "..\Lulu\LICENSE-KuroCat.txt" >nul || exit /b 1
copy /Y "lulu\LICENSE.txt" "..\Lulu\LICENSE-Lulu.txt" >nul || exit /b 1
copy /Y "lulu\LICENSE-atlas.txt" "..\Lulu\LICENSE-atlas.txt" >nul || exit /b 1
copy /Y "..\docs\USAGE.md" "..\Lulu\USAGE.md" >nul || exit /b 1
echo Built %~dp0Lulu\Lulu.exe
