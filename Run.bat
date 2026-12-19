@echo off
cd /d "%~dp0"
if not exist Snake.exe (
    echo Build Snake.exe first with Ctrl+Shift+B in VS Code.
    pause
    exit /b 1
)
start "" "%SystemRoot%\System32\conhost.exe" "%CD%\Snake.exe"
