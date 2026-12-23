@echo off
setlocal

cd /d "%~dp0"

echo ========================================
echo       Snake Evolution Release Build
echo ========================================
echo.

if not exist "dist" mkdir "dist"

gcc -std=c11 -Wall -Wextra -O2 -s ^
-Iinclude ^
main.c ^
src/food.c ^
src/game.c ^
src/gui.c ^
src/gui_input.c ^
src/gui_menu.c ^
src/gui_name.c ^
src/gui_pages.c ^
src/gui_render.c ^
src/gui_round.c ^
src/gui_setting.c ^
src/map.c ^
src/rank.c ^
src/snake.c ^
src/sound.c ^
-o dist/Snake.exe ^
-mwindows -lgdi32 -luser32 -lwinmm -lm

if errorlevel 1 (
    echo.
    echo [ERROR] Release build failed!
    pause
    exit /b 1
)

echo.
echo [SUCCESS] Release build completed.
echo Output: dist\Snake.exe
echo.

echo ===== DLL Dependencies =====
objdump -p dist\Snake.exe | findstr "DLL Name"

echo.
pause