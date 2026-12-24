@echo off
rem Build the Qt preset and package a complete, directly runnable zip.
rem Messages are ASCII on purpose: cmd.exe reads this file with the local code page.
setlocal

set "PRESET=%~1"
if "%PRESET%"=="" set "PRESET=qt-release"
if /I "%PRESET%"=="qt-release" goto :ok
if /I "%PRESET%"=="qt-debug" goto :ok
goto :bad_preset

:ok
pushd "%~dp0.."
if errorlevel 1 (
    echo cpp-new: cannot enter the project root directory.
    exit /b 1
)

cmake --preset %PRESET%
if errorlevel 1 goto :failed

cmake --build --preset %PRESET%
if errorlevel 1 goto :failed

cmake --build --preset %PRESET% --target package
if errorlevel 1 goto :failed

popd
exit /b 0

:failed
popd
exit /b 1

:bad_preset
echo cpp-new: unknown preset "%PRESET%". Expected: qt-release ^| qt-debug
exit /b 2
