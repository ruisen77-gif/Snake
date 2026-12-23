#include "input.h"
#include <windows.h>

/* ================= 窗口焦点检测 ================= */

/*
 * 功能：判断当前游戏控制台是否处于前台
 *
 * 返回1：允许接收键盘输入
 * 返回0：禁止接收键盘输入
 */
static int IsGameWindowActive(void)
{
    /* 获取当前控制台窗口句柄 */
    HWND hwnd = GetConsoleWindow();

    /* 获取当前前台窗口句柄 */
    HWND foreground = GetForegroundWindow();

    /* 前台窗口暂时不存在 */
    if (foreground == NULL)
    {
        return 0;
    }

    /*
     * 部分现代终端使用伪控制台，
     * 无法通过传统控制台句柄判断焦点。
     * 此时保留原有键盘输入能力。
     */
    if (hwnd == NULL || !IsWindowVisible(hwnd))
    {
        return 1;
    }

    /* 控制台窗口已经最小化 */
    if (IsIconic(hwnd))
    {
        return 0;
    }

    /* 判断前台窗口是否为当前游戏窗口 */
    if (GetAncestor(foreground, GA_ROOT) !=
        GetAncestor(hwnd, GA_ROOT))
    {
        return 0;
    }

    return 1;
}

// GetAsyncKeyState：异步检测键盘，非阻塞！
 
static int IsKeyPressed(int vkCode)
{
    // 如果最高位为 1，代表该按键此刻处于按下状态
    return (GetAsyncKeyState(vkCode) & 0x8000) ? 1 : 0;
}

//读取按键状态
static InputKey ReadKey(void)
{
    //  WASD 与方向键统一映射
    if (IsKeyPressed(VK_UP) || IsKeyPressed('W'))
    {
        return INPUT_UP;
    }

    if (IsKeyPressed(VK_DOWN) || IsKeyPressed('S'))
    {
        return INPUT_DOWN;
    }

    if (IsKeyPressed(VK_LEFT) || IsKeyPressed('A'))
    {
        return INPUT_LEFT;
    }

    if (IsKeyPressed(VK_RIGHT) || IsKeyPressed('D'))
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
    /* 控制台缩放 */
    if (IsKeyPressed(VK_F2)) return INPUT_ZOOM_OUT;
    if (IsKeyPressed(VK_F3)) return INPUT_ZOOM_IN;
    if (IsKeyPressed(VK_F4)) return INPUT_AUTO;
    
    /* 音效开关 */
    if (IsKeyPressed(VK_F5)) return INPUT_SOUND;

        /* 【新增】数字键 1~5 选择初始速度档位（同时支持主键盘和小键盘） */
    if (IsKeyPressed('1') ||
        IsKeyPressed(VK_NUMPAD1))
        return INPUT_LEVEL_1;

    if (IsKeyPressed('2') ||
        IsKeyPressed(VK_NUMPAD2))
        return INPUT_LEVEL_2;

    if (IsKeyPressed('3') ||
        IsKeyPressed(VK_NUMPAD3))
        return INPUT_LEVEL_3;

    if (IsKeyPressed('4') ||
        IsKeyPressed(VK_NUMPAD4))
        return INPUT_LEVEL_4;

    if (IsKeyPressed('5') ||
        IsKeyPressed(VK_NUMPAD5))
        return INPUT_LEVEL_5;


    // 没有任何按键按下
    return INPUT_NONE;
}

/* ================= 获取键盘输入 ================= */

/*
 * 功能：获取当前有效的键盘输入
 *
 * 1. 检测游戏窗口是否处于前台
 * 2. 防止后台窗口响应键盘操作
 * 3. 防止长按按键重复触发
 * 4. 防止切回游戏时误触按键
 */
InputKey GetInput(void)
{
    /* 保存上一次按键状态 */
    static InputKey last = INPUT_NONE;

    /* 记录上一次窗口是否处于前台 */
    static int wasActive = 1;

    /* 默认不返回任何按键 */
    InputKey ret = INPUT_NONE;

    /* 获取当前窗口状态 */
    int active = IsGameWindowActive();

    /* 1. 游戏窗口失去焦点 */
    if (!active)
    {
        wasActive = 0;

        last = INPUT_NONE;

        return INPUT_NONE;
    }

    /* 2. 获取当前按键状态 */
    InputKey now = ReadKey();

    /* 3. 刚刚切回游戏窗口 */
    if (!wasActive)
    {
        /* 同步当前按键状态 */
        last = now;

        wasActive = 1;

        /* 忽略切回窗口时已经按住的按键 */
        return INPUT_NONE;
    }

    /* 4. 判断按键状态是否发生变化 */
    if (now != last)
    {
        ret = now;
    }

    /* 5. 保存当前按键状态 */
    last = now;

    return ret;
}

// 获取控制台鼠标坐标
static BOOL GetConsoleMousePosition(POINT screenPoint, SHORT *x, SHORT *y)
{
    HWND hwnd;
    RECT clientRect;
    POINT clientPoint;
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE output;
    int width;
    int height;

    hwnd = GetConsoleWindow();

    if (hwnd == NULL)
    {
        return FALSE;
    }

    // 获取鼠标位置对应的控制台客户区坐标
    clientPoint = screenPoint;

    if (!ScreenToClient(hwnd, &clientPoint))
    {
        return FALSE;
    }

    if (!GetClientRect(hwnd, &clientRect))
    {
        return FALSE;
    }

    // 获取控制台当前可见区域大小
    output = GetStdHandle(STD_OUTPUT_HANDLE);

    if (output == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }

    if (!GetConsoleScreenBufferInfo(output, &csbi))
    {
        return FALSE;
    }

    width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
    height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;

    if (width <= 0 || height <= 0)
    {
        return FALSE;
    }

    if (clientRect.right <= clientRect.left ||
        clientRect.bottom <= clientRect.top)
    {
        return FALSE;
    }

    // 将窗口像素坐标换算为控制台字符坐标
    *x = (SHORT)(clientPoint.x * width /
        (clientRect.right - clientRect.left));

    *y = (SHORT)(clientPoint.y * height /
        (clientRect.bottom - clientRect.top));

    // 鼠标位于控制台可见区域之外
    if (*x < 0 || *x >= width || *y < 0 || *y >= height)
    {
        return FALSE;
    }

    return TRUE;
}


// 获取鼠标点击事件
BOOL GetMouseInput(MouseInput *mouse)
{
    static int lastLeft = 0;         // 上次左键状态，用于只在按下瞬间触发一次
    static int lastRight = 0;        // 上次右键状态
    static int initialized = 0;      // 是否已经记录过初始鼠标状态

    int nowLeft;
    int nowRight;
    HWND hwnd;
    HWND fg;

    POINT point;

    if (mouse == NULL)
    {
        return FALSE;
    }

    mouse->type = MOUSE_NONE;

    nowLeft = IsKeyPressed(VK_LBUTTON);
    nowRight = IsKeyPressed(VK_RBUTTON);

    /*
     * 窗口失去焦点（或最小化）时不响应鼠标点击：
     * 只同步按键状态，避免切回窗口时把之前按住/松开的点击误判成新点击
     */
    hwnd = GetConsoleWindow();
    fg = GetForegroundWindow();
    if (hwnd == NULL || fg == NULL ||
        GetAncestor(fg, GA_ROOT) != hwnd || IsIconic(hwnd))
    {
        lastLeft = nowLeft;
        lastRight = nowRight;
        initialized = 1;
        return FALSE;
    }

    /* 【新增】第一次调用只记录状态，不把进入界面前就按住的左键当成点击 */
    if (!initialized)
    {
        lastLeft = nowLeft;
        lastRight = nowRight;
        initialized = 1;
        return FALSE;
    }

    // 只在鼠标刚按下时触发一次，长按不会重复触发
    if (nowLeft && !lastLeft)
    {
        mouse->type = MOUSE_LEFT_CLICK;
    }
    else if (nowRight && !lastRight)
    {
        mouse->type = MOUSE_RIGHT_CLICK;
    }
    else
    {
        lastLeft = nowLeft;
        lastRight = nowRight;
        return FALSE;
    }

    lastLeft = nowLeft;
    lastRight = nowRight;

    // 获取鼠标屏幕坐标
    if (!GetCursorPos(&point))
    {
        mouse->type = MOUSE_NONE;
        return FALSE;
    }

    // 转换为控制台字符坐标
    if (!GetConsoleMousePosition(point, &mouse->x, &mouse->y))
    {
        mouse->type = MOUSE_NONE;
        return FALSE;
    }

    return TRUE;
}
