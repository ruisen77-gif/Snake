#ifndef SNAKE_GUI_MENU_H
#define SNAKE_GUI_MENU_H
#include "menu.h"
#include "gui_input.h"

/* 返回 1 表示确认执行 *selection，0 表示仅更新光标或无操作。 */
int GuiMenuHandle(MenuState *selection, int saved, const GuiEvent *event);
void GuiMenuDraw(MenuState selection, int saved, const wchar_t *name);
void GuiMenuShutdown(void);
#endif
