#ifndef SNAKE_GUI_SETTING_H
#define SNAKE_GUI_SETTING_H
#include "map.h"

/* 1 开始，0 返回，-1 关闭窗口。只在确认时修改输出参数。 */
int GuiChooseSettings(MapMode *map, int *level, const wchar_t *player);
#endif
