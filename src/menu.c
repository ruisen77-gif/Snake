#include <windows.h>
#include "menu.h"
#include "input.h"
#include <stdio.h>
#include <stdlib.h>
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

 //绘制菜单
void MenuRender(MenuState State)
{
    /* 菜单文字不变，只更新第 9 列的三个指示符，坐标从 0 开始。 */
    if (menuDrawn)
    {
        CHAR_INFO marks[3] = {0};
        for (int i = 0; i < 3; ++i)
        {
            marks[i].Char.UnicodeChar = (State == (MenuState)i) ? '>' : ' ';
            marks[i].Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
        }
        COORD size = {1, 3}, origin = {0, 0};
        SMALL_RECT rect = {8, 4, 8, 6};
        if (WriteConsoleOutputW(GetStdHandle(STD_OUTPUT_HANDLE), marks,
                                size, origin, &rect) && rect.Bottom == 6 && rect.Right == 8)
            return;
    }

    /* 进入菜单或局部写入失败时才完整绘制。 */
    ClearScreen();

    printf("=====================================\n");
    printf("           SNAKE EVOLUTION           \n");
    printf("=====================================\n");
    printf("\n");

    const char *options[] = {"开始游戏", "查看排行榜", "退出游戏"};
    for (int i = 0; i < 3; i++)
    {
        // 当前高亮项前面打 >
        printf("        %c  %s\n", (State == (MenuState)i) ? '>' : ' ', options[i]);
    }

    printf("\n=====================================\n");
    printf("  ↑↓ 选择   ENTER 确认   ESC 退出\n");
    puts(DisplayHint());
    fflush(stdout);
    menuDrawn = 1;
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
