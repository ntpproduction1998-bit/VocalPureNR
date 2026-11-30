@echo off
setlocal
cd /d "%~dp0.."
echo ========================================================
echo   BUILDING VOCALPURE NR (WINDOWS 64-BIT VST3)
echo ========================================================

cmake -B build -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo [ERROR] Can cai dat Visual Studio 2022 (Desktop C++) va CMake tren may, hoac dung GitHub Actions.
    pause
    exit /b 1
)

cmake --build build --config Release --parallel
if %errorlevel% neq 0 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

set "VST3_DEST=C:\Program Files\Common Files\VST3"
if not exist "%VST3_DEST%" mkdir "%VST3_DEST%"
xcopy /E /I /Y "build\VocalPureNR_artefacts\Release\VST3\VocalPure NR.vst3" "%VST3_DEST%\VocalPure NR.vst3"

echo ========================================================
echo   THANH CONG! Da cai dat vao: %VST3_DEST%\VocalPure NR.vst3
echo ========================================================
pause