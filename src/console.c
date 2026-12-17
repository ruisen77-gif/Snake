#include <windows.h>

#include "console.h"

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
