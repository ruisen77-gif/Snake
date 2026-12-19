#include <windows.h>
#include "menu.h"
#include "input.h"
#include <wchar.h>
#include "console.h"

static int menuDrawn = 0;
static int g_confirmed = 0;     //是否按下了确认

 //初始化菜单
void MenuInit(MenuState *State)
{
    *State = MENU_START;    
    menuDrawn = 0;
    g_confirmed = 0;
}              

/* 按控制台显示列居中。菜单中的汉字占两列，ASCII 占一列。 */
static void CenterLine(HANDLE out, SMALL_RECT view, int y, const wchar_t *line)
{
    int width = view.Right - view.Left + 1;
    int cells = 0, count = 0;
    if (y > view.Bottom) return;
    if (y == view.Bottom) --width; /* 防止写满最后一行触发滚屏 */
    while (line[count])
    {
        int step = line[count] >= 0x4e00 ? 2 : 1;
        if (cells + step > width) break;
        cells += step;
        ++count;
    }
    COORD pos = {(SHORT)(view.Left + (width - cells) / 2), (SHORT)y};
    DWORD written;
    if (count && SetConsoleCursorPosition(out, pos))
        WriteConsoleW(out, line, count, &written, NULL);
}

void MenuRender(MenuState State)
{
    static COORD marker;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD written;
    /* 上下移动时只改箭头，不清屏。 */
    if (menuDrawn)
    {
        int i;
        for (i = 0; i < 3; ++i)
        {
            COORD pos = {marker.X, (SHORT)(marker.Y + i)};
            if (!WriteConsoleOutputCharacterW(out, State == (MenuState)i ? L">" : L" ",
                                              1, pos, &written) || written != 1)
                break;
        }
        if (i == 3) return;
    }

    menuDrawn = 0;
    ClearScreen();
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(out, &info)) return;
    SMALL_RECT view = info.srWindow;
    int width = view.Right - view.Left + 1;
    int height = view.Bottom - view.Top + 1;
    int top = view.Top + (height > 11 ? (height - 11) / 2 : 0);
    const wchar_t *bar = L"=====================================";
    const wchar_t *options[] = {L"开始游戏", L"查看排行榜", L"退出游戏"};
    CenterLine(out, view, top, bar);
    CenterLine(out, view, top + 1, L"SNAKE EVOLUTION");
    CenterLine(out, view, top + 2, bar);
    for (int i = 0; i < 3; ++i)
        CenterLine(out, view, top + 4 + i, options[i]);
    CenterLine(out, view, top + 8, bar);
    CenterLine(out, view, top + 9, L"↑↓ 选择   ENTER 确认   ESC 退出");
    wchar_t hint[80];
    if (MultiByteToWideChar(CP_UTF8, 0, DisplayHint(), -1, hint, 80))
        CenterLine(out, view, top + 10, hint);

    /* 最长选项宽 10 列，箭头与文字间隔两列。 */
    if (width >= 2 && height >= 7)
    {
        marker.X = (SHORT)(view.Left + (width >= 16 ? (width - 16) / 2 : 0));
        marker.Y = (SHORT)(top + 4);
        COORD pos = {marker.X, (SHORT)(marker.Y + State)};
        menuDrawn = WriteConsoleOutputCharacterW(out, L">", 1, pos, &written)
                    && written == 1;
    }
}

//输入处理菜单
void MenuHandleInput(MenuState *State,InputKey key)
{
    switch (key)
    {
        case INPUT_UP://按下上移键
        if (*State == MENU_START)
        {
            *State = MENU_EXIT;
        }
        else 
        {
            *State = (MenuState) (*State-1);
        }
        break;

        case INPUT_DOWN://按下下移键
        if (*State == MENU_EXIT)
        {
            *State = MENU_START;
        }
        else 
        {
            *State = (MenuState) (*State+1);
        }
        break;

        case INPUT_CONFIRM:
        g_confirmed = 1;
        break;
        
        case INPUT_EXIT:
        *State = MENU_EXIT;
        g_confirmed = 1;
        break;

        default:
        break;
    }
}   

//是否按下了确认
int MenuIsConfirmed(void)
{
    return g_confirmed;
}   

//清空确认标志
void MenuClearConfirmed(void)
{
    g_confirmed = 0;
}                          
