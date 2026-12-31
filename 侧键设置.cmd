@echo off
if not exist "%~dp0work\Sidekick.exe" call "%~dp0native\build.cmd"
if not exist "%~dp0work\Sidekick.exe" exit /b 1
start "" "%~dp0work\Sidekick.exe" --settings
