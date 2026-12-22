#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <windows.h>

#include "console.h"
#include "sound.h"

/* ================= 控制台输入模式管理 ================= */

/* 保存原有控制台输入模式 */
static DWORD g_oldInputMode = 0;

/* 是否成功保存输入模式 */
static int g_inputModeSaved = 0;

/*
 * 功能：关闭控制台快速编辑模式
 * 防止鼠标点击导致游戏暂停或黑屏
 */
void DisableQuickEdit(void)
{
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);

    DWORD mode;

    /* 检查控制台句柄 */
    if (input == INVALID_HANDLE_VALUE ||
        input == NULL)
    {
        return;
    }

    /* 获取当前输入模式 */
    if (!GetConsoleMode(input, &mode))
    {
        return;
    }

    /* 保存原有输入模式 */
    if (!g_inputModeSaved)
    {
        g_oldInputMode = mode;

        g_inputModeSaved = 1;
    }

    /* 允许修改扩展输入模式 */
    mode |= ENABLE_EXTENDED_FLAGS;

    /* 关闭快速编辑模式 */
    mode &= ~ENABLE_QUICK_EDIT_MODE;

    /* 应用新的输入模式 */
    SetConsoleMode(input, mode);
}

/*
 * 功能：恢复原有控制台输入模式
 */
void RestoreInputMode(void)
{
    if (!g_inputModeSaved)
    {
        return;
    }

    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);

    if (input != INVALID_HANDLE_VALUE &&
        input != NULL)
    {
        if (SetConsoleMode(input, g_oldInputMode))
        {
            g_inputModeSaved = 0;
        }
    }
}

/*
 * 清空控制台
 * 使用 Windows API 清除屏幕内容，
 * 避免使用 system("cls") 反复调用系统命令。
 */
void ClearScreen(void)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD cellCount;
    DWORD written;
    COORD home = {0, 0};

    /* 获取控制台缓冲区信息 */
    if (!GetConsoleScreenBufferInfo(hConsole, &csbi))
        return;

    /* 计算控制台总字符数 */
    cellCount = (DWORD)csbi.dwSize.X * csbi.dwSize.Y;

    /* 用空格覆盖整个控制台缓冲区 */
    FillConsoleOutputCharacterA(
        hConsole, ' ', cellCount, home, &written
    );

    /* 清除旧字符的颜色属性 */
    FillConsoleOutputAttribute(
        hConsole, csbi.wAttributes, cellCount, home, &written
    );

    /* 将光标移动到左上角 */
    SetConsoleCursorPosition(hConsole, home);
}

/*
 * 隐藏控制台光标
 */
void HideCursor(void)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;

    /* 获取当前光标信息 */
    if (!GetConsoleCursorInfo(hConsole, &cursorInfo))
        return;

    /* 设置光标不可见 */
    cursorInfo.bVisible = FALSE;

    SetConsoleCursorInfo(hConsole, &cursorInfo);
}

/*
 * 显示控制台光标
 */
void RestoreConsoleCursor(void)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;

    if (!GetConsoleCursorInfo(hConsole, &cursorInfo))
        return;

    cursorInfo.bVisible = TRUE;

    SetConsoleCursorInfo(hConsole, &cursorInfo);
}

/* 仅对可见的传统控制台修改字体。保留原始设置以便退出时还原。 */
typedef struct {
    CONSOLE_FONT_INFOEX font;
    CONSOLE_SCREEN_BUFFER_INFO info;
    RECT bounds;
} Display;
static Display original;
static HWND window;
static HANDLE output;
static int enabled, changed;
static const char *hint = "Use terminal zoom";

/* 返回控制台快捷键提示 */
const char *DisplayHint(void)
{
    if (SoundIsEnabled())
    {
        return "F2: Smaller  F3: Larger  F4: Auto  F5: Sound ON";
    }

    return "F2: Smaller  F3: Larger  F4: Auto  F5: Sound OFF";
}

static int ReadDisplay(Display *d)
{
    d->font.cbSize = sizeof d->font;
    return GetCurrentConsoleFontEx(output, FALSE, &d->font)
        && GetConsoleScreenBufferInfo(output, &d->info)
        && GetWindowRect(window, &d->bounds);
}

/* 先缩小可视区域再调整缓冲区，避免窗口超过缓冲区。 */
static int Layout(COORD size, SMALL_RECT view)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(output, &info)) return 0;
    SMALL_RECT small = {0,0,info.srWindow.Right-info.srWindow.Left,
                             info.srWindow.Bottom-info.srWindow.Top};
    if (small.Right >= size.X) small.Right = size.X-1;
    if (small.Bottom >= size.Y) small.Bottom = size.Y-1;
    return SetConsoleWindowInfo(output, TRUE, &small)
        && SetConsoleScreenBufferSize(output, size)
        && SetConsoleWindowInfo(output, TRUE, &view);
}

static void Rollback(Display *d)
{
    SetCurrentConsoleFontEx(output, FALSE, &d->font);
    Layout(d->info.dwSize, d->info.srWindow);
    SetWindowPos(window, NULL, d->bounds.left, d->bounds.top, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void RestoreDisplay(void)
{
    if (changed) Rollback(&original);
}

int ScaleDisplay(int step)
{
    Display before = {0}, after = {0};
    MONITORINFO monitor = {0};
    monitor.cbSize = sizeof monitor;
    if (!enabled) return 0;
    hint = "Zoom unavailable";
    if (IsZoomed(window))
    {
        hint = "Restore window to zoom";
        return 1;
    }
    if (!ReadDisplay(&before) ||
        !GetMonitorInfo(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor))
        return 1;
    RECT work = monitor.rcWork;
    int w = work.right-work.left, h = work.bottom-work.top;
    int cols = FRAME_COLS+4, rows = FRAME_ROWS+2;
    int fx = original.font.dwFontSize.X, fy = original.font.dwFontSize.Y;
    int target = before.font.dwFontSize.Y + step*2;
    if (!step)
    {
        int byWidth = (int)(0.90*w*fy/(cols*fx));
        int byHeight = (int)(0.85*h/rows);
        target = byWidth < byHeight ? byWidth : byHeight;
        if (target > 120) target = 120;
    }
    hint = "Zoom limit  F4: Auto";
    if (target < 8 || target > 120) return 1;
    CONSOLE_FONT_INFOEX font = original.font;
    font.dwFontSize.Y = (SHORT)target;
    font.dwFontSize.X = (SHORT)((target*fx + fy/2)/fy);
    COORD size = {cols, rows};
    SMALL_RECT view = {0,0,cols-1,rows-1};
    if (!SetCurrentConsoleFontEx(output, FALSE, &font)) return 1;
    COORD maxSize = GetLargestConsoleWindowSize(output);
    if (maxSize.X >= cols && maxSize.Y >= rows && Layout(size, view)
        && ReadDisplay(&after) && after.info.srWindow.Right == cols-1
        && after.info.srWindow.Bottom == rows-1
        && (!step || (after.font.dwFontSize.Y-before.font.dwFontSize.Y)*step > 0))
    {
        int dx = w-(after.bounds.right-after.bounds.left);
        int dy = h-(after.bounds.bottom-after.bounds.top);
        if (dx >= 0 && dy >= 0 && SetWindowPos(window, NULL,
            work.left+dx/2, work.top+dy/2, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE))
        {
            changed = 1;
            hint = "F2: Smaller  F3: Larger  F4: Auto";
            return 1;
        }
    }
    Rollback(&before);
    return 1;
}

int InitDisplay(void)
{
    output = GetStdHandle(STD_OUTPUT_HANDLE);
    window = GetConsoleWindow();
    /* 避免缩小共享终端的历史缓冲区。 */
    DWORD pid;
    enabled = GetConsoleProcessList(&pid, 1) == 1 && window && IsWindowVisible(window) && ReadDisplay(&original)
           && original.font.dwFontSize.X > 0 && original.font.dwFontSize.Y > 0;
    ScaleDisplay(0);
    return enabled && changed;
}

int DisplayChanged(void)
{
    static SMALL_RECT last;
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(output, &info)) return 0;
    SMALL_RECT r = info.srWindow;
    int dirty = r.Left != last.Left || r.Top != last.Top ||
                r.Right != last.Right || r.Bottom != last.Bottom;
    last = r;
    return dirty;
}

void FramePosition(int *left, int *top)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    *left = *top = 0;
    if (!GetConsoleScreenBufferInfo(output, &info)) return;
    SMALL_RECT r = info.srWindow;
    int dx = r.Right-r.Left+1-FRAME_COLS;
    int dy = r.Bottom-r.Top+1-FRAME_ROWS;
    *left = r.Left + (dx > 0 ? dx/2 : 0);
    *top = r.Top + (dy > 0 ? dy/2 : 0);
}
