#include "input.h"
#include <windows.h>

// GetAsyncKeyState：异步检测键盘，非阻塞！
 
static int IsKeyPressed(int vkCode)
{
    // 如果最高位为 1，代表该按键此刻处于按下状态
    return (GetAsyncKeyState(vkCode) & 0x8000) ? 1 : 0;
}

//读取按键状态
static InputKey ReadKey(void)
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
    if (IsKeyPressed(VK_F2)) return INPUT_ZOOM_OUT;
    if (IsKeyPressed(VK_F3)) return INPUT_ZOOM_IN;
    if (IsKeyPressed(VK_F4)) return INPUT_AUTO;
    // 没有任何按键按下
    return INPUT_NONE;
}

//获取按键输入：只在按键刚按下那一瞬间返回一次（为了防止暂停、确认这类按键被连续触发）
InputKey GetInput(void)
{
    static InputKey last = INPUT_NONE;  //上次的按键状态
    InputKey now = ReadKey();           //现在读取到的按键
    InputKey ret = INPUT_NONE;          //准备返回的结果，默认没按键
    if (now != last)
    {
        ret = now;
    }
    last = now;                         //更新上一次状态，供下次参考
    return ret;
}