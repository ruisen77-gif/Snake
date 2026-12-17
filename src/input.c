#include "input.h"
#include <windows.h>

// GetAsyncKeyState：异步检测键盘，非阻塞！
 
static int IsKeyPressed(int vkCode)
{
    // 如果最高位为 1，代表该按键此刻处于按下状态
    return (GetAsyncKeyState(vkCode) & 0x8000) ? 1 : 0;
}

InputKey GetInput(void)
{
    if (IsKeyPressed(VK_UP))
    {
        return INPUT_UP;
    }
    if (IsKeyPressed(VK_DOWN))
    {
        return INPUT_DOWN;
    }
    if (IsKeyPressed(VK_LEFT))
    {
        return INPUT_LEFT;
    }
    if (IsKeyPressed(VK_RIGHT))
    {
        return INPUT_RIGHT;
    }
    if (IsKeyPressed(VK_SPACE))
    {
        return INPUT_PAUSE;
    }
    if (IsKeyPressed(VK_RETURN))
    {
        return INPUT_CONFIRM;   
    }
    if (IsKeyPressed(VK_ESCAPE))
    {
        return INPUT_EXIT;
    }
    // 没有任何按键按下
    return INPUT_NONE;
}
