@echo off
setlocal
cd /d "%~dp0"
gcc -std=c11 -Wall -Wextra -g -Iinclude main.c src/food.c src/game.c src/gui.c src/gui_input.c src/gui_menu.c src/gui_name.c src/gui_pages.c src/gui_render.c src/gui_round.c src/gui_setting.c src/map.c src/rank.c src/snake.c src/sound.c -o Snake.exe -mwindows -lgdi32 -luser32 -lwinmm -lm
if errorlevel 1 (
  pause
  exit /b 1
)
start "" "Snake.exe"
