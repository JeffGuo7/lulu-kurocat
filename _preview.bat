@echo off
setlocal
call "%~dp0windows\msvc-env.cmd" || exit /b 1
cd /d "%~dp0"
if not exist build_preview mkdir build_preview
pushd windows
rc /nologo /fo ..\build_preview\lulu.res resource.rc
if errorlevel 1 exit /b 1
popd
cl /nologo /std:c++17 /O2 /MT /EHsc /utf-8 /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /W0 ^
   windows\tools\render_preview.cpp build_preview\lulu.res ^
   /Fe:build_preview\render_preview.exe ^
   /Fo:build_preview\ ^
   /link gdiplus.lib user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib
if errorlevel 1 exit /b 1
echo OK
