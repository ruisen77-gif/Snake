#ifndef SNAKE_GUI_ROUND_H
#define SNAKE_GUI_ROUND_H
#include "gui_input.h"
#include "game.h"

/* 每局一个时钟，与 Game 一起保留到本局结束。 */
typedef struct {
    DWORD lastTick, lastMove;
    int turned;
} GuiRound;

typedef enum { ROUND_IDLE, ROUND_REDRAW, ROUND_MENU, ROUND_FINISHED } RoundAction;

void GuiRoundStart(GuiRound *round, DWORD now);
void GuiRoundResume(GuiRound *round, Game *game, DWORD now);
RoundAction GuiRoundStep(GuiRound *round, Game *game, DWORD now, int active);
#endif
