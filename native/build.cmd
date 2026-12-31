@echo off
setlocal
cd /d "%~dp0.."
if not exist work mkdir work
if not defined SIDEKICK_OUT set "SIDEKICK_OUT=Sidekick"
if not defined VSCMD_VER call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
set "flags=/DUNICODE /D_UNICODE /nologo /std:c++17 /utf-8 /W4 /WX /O1 /MT /guard:cf /GS /EHsc"
cl %flags% native\test.cpp /Fo:work\test-native.obj /Fe:work\test-native.exe user32.lib || exit /b 1
work\test-native.exe || exit /b 1
cl %flags% native\dispatch-test.cpp /Fo:work\dispatch-test.obj /Fe:work\dispatch-test.exe user32.lib imm32.lib shell32.lib /link /subsystem:console || exit /b 1
work\dispatch-test.exe || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File native\icon.ps1 || exit /b 1
rc /nologo /fo work\panel.res native\panel.rc || exit /b 1
cl %flags% /GL native\main.cpp native\panel.cpp native\picker.cpp /Fo:work\ /Fe:work\%SIDEKICK_OUT%.exe work\panel.res advapi32.lib gdi32.lib user32.lib imm32.lib shell32.lib delayimp.lib /link /delayload:advapi32.dll /delayload:shell32.dll /LTCG /OPT:REF /OPT:ICF /guard:cf /subsystem:windows /manifestdependency:"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'" || exit /b 1
start "" /wait work\%SIDEKICK_OUT%.exe --test-panel
if errorlevel 1 exit /b 1
echo PASS: panel, picker, swap, timing, old profiles and isolated startup tests
