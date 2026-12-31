@echo off
if exist "%~dp0work\Sidekick.exe" (
    start "" "%~dp0work\Sidekick.exe" --run
    exit /b
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\launch.ps1" -Mode remap
if errorlevel 1 pause
