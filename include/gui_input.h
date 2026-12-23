#ifndef SNAKE_GUI_INPUT_H
#define SNAKE_GUI_INPUT_H
#include "input.h"

typedef enum { GUI_KEY, GUI_CLICK, GUI_FOCUS_LOST } GuiEventType;
typedef struct {
    GuiEventType type;
    InputKey key;
    MouseEventType button;
    int x, y; /* 逻辑画布像素，非控制台行列 */
} GuiEvent;

void GuiInputInit(void);
void GuiInputClear(void);
int GuiNextEvent(GuiEvent *event);
#endif
