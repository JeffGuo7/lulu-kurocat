@echo off
setlocal
cd /d "%~dp0"
call windows\msvc-env.cmd || exit /b 1
if not exist build_preview mkdir build_preview
set "FLAGS=/nologo /std:c++17 /utf-8 /EHsc /O2 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /Ishared /Fo:build_preview\"
for %%F in (tests\win-input\*_test.cpp tests\music-players\*_test.cpp tests\skin-format\*_test.cpp tests\key-sound\*_test.cpp) do (
    cl %FLAGS% %%F /Fe:build_preview\%%~nF.exe /link user32.lib || exit /b 1
    build_preview\%%~nF.exe || exit /b 1
)
cl %FLAGS% tests\rig\rig_test.cpp /Fe:build_preview\rig_test.exe || exit /b 1
build_preview\rig_test.exe tests\rig\golden.tsv || exit /b 1
cl %FLAGS% tests\update-verify\update_verify_test.cpp /Fe:build_preview\update_verify_test.exe || exit /b 1
pushd build_preview
update_verify_test.exe || exit /b 1
popd
echo All native tests passed.
