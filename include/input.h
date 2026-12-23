#ifndef INPUT_H
#define INPUT_H

#include <windows.h>

/* ================= 键盘输入类型 ================= */

typedef enum
{
    INPUT_NONE,         // 无输入

    INPUT_UP,           // 向上
    INPUT_DOWN,         // 向下
    INPUT_LEFT,         // 向左
    INPUT_RIGHT,        // 向右

    INPUT_PAUSE,        // 暂停或继续游戏
    INPUT_CONFIRM,      // 确认
    INPUT_SOUND,        // 切换音效
    INPUT_EXIT,         // 返回或退出

    INPUT_LEVEL_1,      // 速度一档
    INPUT_LEVEL_2,      // 速度二档
    INPUT_LEVEL_3,      // 速度三档
    INPUT_LEVEL_4,      // 速度四档
    INPUT_LEVEL_5       // 速度五档

} InputKey;

/* ================= 鼠标输入类型 ================= */

typedef enum
{
    MOUSE_NONE,          // 无鼠标事件
    MOUSE_LEFT_CLICK,    // 鼠标左键
    MOUSE_RIGHT_CLICK    // 鼠标右键

} MouseEventType;

#endif