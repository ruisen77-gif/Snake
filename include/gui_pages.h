#ifndef SNAKE_GUI_PAGES_H
#define SNAKE_GUI_PAGES_H
#include "game.h"

/* 返回 1 代表返回菜单，0 代表用户关闭了窗口。 */
int GuiShowHelp(void);
int GuiShowRanks(void);
/* 仅在 ROUND_FINISHED 事件上调用。成功或未上榜返回 NULL，失败返回提示文字。 */
const wchar_t *GuiRecordResult(const Game *game, const wchar_t *player);
#endif
