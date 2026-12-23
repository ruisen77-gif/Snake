#ifndef SNAKE_GUI_RENDER_H
#define SNAKE_GUI_RENDER_H
#include "game.h"
#include <wchar.h>

enum {
    GUI_CELL = 20, GUI_PAD = 20,
    GUI_BOARD_W = MAP_WIDTH * GUI_CELL,
    GUI_BOARD_H = MAP_HEIGHT * GUI_CELL,
    GUI_GAME_W = GUI_BOARD_W + 2 * GUI_PAD,
    GUI_GAME_H = GUI_BOARD_H + 2 * GUI_PAD + 84
};

/* 只读游戏数据。调用前先初始化 GuiInit。 */
void GuiRenderGame(const Game *game, const wchar_t *playerName);
void GuiRenderShutdown(void);
#endif
