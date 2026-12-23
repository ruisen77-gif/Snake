#ifndef SNAKE_GUI_NAME_H
#define SNAKE_GUI_NAME_H
#include "name.h"

/* 1 确认，0 取消，-1 关闭窗口或初始化失败。仅确认后写入 name。 */
int GuiReadName(wchar_t *name,int capacity,NameMode mode);
#endif
