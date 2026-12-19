#include "game.h"
#include "menu.h"
#include "render.h"
#include "rank.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>  // 提供 Sleep() 等 Windows API

#include "config.h"
#include "snake.h"
#include "food.h"
#include "console.h"
#include "input.h"  // 引入队友开发的键盘输入模块

/*
 * 功能：处理玩家的方向输入
 *
 * 将输入模块的 InputKey 枚举转换成
 * 蛇身模块能够识别的移动方向。
 *
 * 返回1：成功改变方向
 * 返回0：方向没有发生变化
 */
static int HandleDirection(Snake *snake, InputKey key)
{
    /* 保存改变之前的方向 */
    int oldDirection = snake->direction;

    switch (key)
    {
        case INPUT_UP:
            ChangeDirection(snake, UP);
            break;

        case INPUT_DOWN:
            ChangeDirection(snake, DOWN);
            break;

        case INPUT_LEFT:
            ChangeDirection(snake, LEFT);
            break;

        case INPUT_RIGHT:
            ChangeDirection(snake, RIGHT);
            break;

        default:
            /* 非方向按键暂时不处理 */
            return 0;
    }

    /* 判断方向是否真正发生了改变 */
    return snake->direction != oldDirection;
}

#define RANK_FILE "rank.dat"

/* 菜单只在选择改变时重绘。 */
static int HandleZoom(InputKey key)
{
    if (key == INPUT_ZOOM_IN) return ScaleDisplay(1);
    if (key == INPUT_ZOOM_OUT) return ScaleDisplay(-1);
    if (key == INPUT_AUTO) return ScaleDisplay(0);
    return 0;
}

static MenuState ChooseMenu(void)
{
    MenuState selection;
    MenuInit(&selection);
    MenuRender(selection);
    DisplayChanged();
    while (!MenuIsConfirmed())
    {
        fflush(stdout);
        Sleep(10);
        MenuState old = selection;
        InputKey key = GetInput();
        int zoom = HandleZoom(key);
        if (DisplayChanged() || zoom)
        {
            MenuState unused;
            MenuInit(&unused); /* 清除菜单局部绘制缓存，保留当前选项 */
            MenuRender(selection);
            DisplayChanged();
            if (zoom) continue;
        }
        MenuHandleInput(&selection, key);
        if (old != selection && !MenuIsConfirmed())
            MenuRender(selection);
    }
    MenuClearConfirmed();
    return selection;
}

static InputKey WaitForChoice(void)
{
    InputKey key;
    fflush(stdout);
    do {
        Sleep(10);
        key = GetInput();
    } while (key != INPUT_CONFIRM && key != INPUT_EXIT);
    return key;
}

static void DrawFrame(const Game *game)
{
    RenderGame(game);
    fflush(stdout);
}

/* 一次移动期间最多成功转向一次。暂停不会重置这个限制。 */
static void PlayRound(Game *game)
{
    int turned = 0;
    /* 进入游戏时清除原有菜单 */
    ClearScreen();
    
    /* 记录当前窗口尺寸，避免首次循环重复刷新 */
    DisplayChanged();
    
    /* 绘制初始游戏画面 */
    DrawFrame(game);
    
    /* 记录上一次移动时间 */
    DWORD lastMove = GetTickCount();
    while (game->state == STATE_PLAYING || game->state == STATE_PAUSED)
    {
        Sleep(10);
        InputKey key = GetInput();
        int zoom = HandleZoom(key);
        if (DisplayChanged() || zoom)
        {
            ClearScreen();
            DrawFrame(game);
        }
        if (key == INPUT_EXIT)
        {
            game->state = STATE_MENU;
            return;
        }
        if (key == INPUT_PAUSE)
        {
            PauseGame(game);
            DrawFrame(game);
            lastMove = GetTickCount();
            continue;
        }
        if (game->state == STATE_PAUSED)
            continue;

        if (!turned)
            turned = HandleDirection(&game->snake, key);

        if (GetTickCount() - lastMove >= (DWORD)game->speed)
        {
            UpdateGame(game);
            turned = 0;
            if (game->state == STATE_PLAYING)
                DrawFrame(game);
            lastMove = GetTickCount();
        }
    }
}

/* 每局只结算一次。当前地图没有障碍物，填满所有格子即获胜。 */
static void RunGame(RankTable *ranks)
{
    Game game = {0};
    InitGame(&game);
    while (game.snake.head != NULL)
    {
        PlayRound(&game);
        if (game.state != STATE_GAMEOVER)
            break;

        RankAdd(ranks, "Player", game.score);
        RankSave(ranks, RANK_FILE);
        if (game.snake.length == MAP_WIDTH * MAP_HEIGHT)
        {
            ClearScreen();
            puts("YOU WIN!");
        }
        else
            RenderGame(&game);

        printf("Final Score: %d   Length: %d\n", game.score, game.snake.length);
        puts("ENTER: Restart   ESC: Menu");
        if (WaitForChoice() == INPUT_EXIT)
            break;
        RestartGame(&game);
    }
    if (game.snake.head == NULL)
    {
        puts("Snake initialization failed. ENTER / ESC: Menu");
        WaitForChoice();
    }
    FreeSnake(&game.snake);
}

/* 仅尝试一次。使用系统目录和宽字符路径，兼容中文及空格。 */
static int StartConsoleHost(void)
{
    wchar_t host[MAX_PATH], exe[32768], command[32768];
    UINT n = GetSystemDirectoryW(host, MAX_PATH);
    if (!n || n + wcslen(L"\\conhost.exe") >= MAX_PATH)
        return 0;
    wcscat(host, L"\\conhost.exe");
    DWORD length = GetModuleFileNameW(NULL, exe, 32768);
    if (!length || length >= 32768)
        return 0;
    int count = swprintf(command, 32768, L"\"%ls\" \"%ls\" --snake-hosted", host, exe);
    if (count < 0 || count >= 32768)
        return 0;

    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION process = {0};
    startup.cb = sizeof startup;
    if (!CreateProcessW(host, command, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
                        NULL, NULL, &startup, &process))
        return 0;
    CloseHandle(process.hThread);
    /* 宿主立即退出时保留原窗口，避免游戏无法启动。 */
    DWORD result = WaitForSingleObject(process.hProcess, 500);
    CloseHandle(process.hProcess);
    return result != WAIT_OBJECT_0;
}

int main(int argc, char **argv)
{
    int hosted = argc > 1 && strcmp(argv[1], "--snake-hosted") == 0;
    /* 在改动原终端编码、读取排行榜之前完成窗口切换。 */
    if (!InitDisplay() && !hosted && StartConsoleHost())
        return 0;

    RankTable ranks = {0};
    UINT oldPage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    srand((unsigned int)time(NULL));
    RankLoad(&ranks, RANK_FILE);
    if (ranks.valid_num < 0 || ranks.valid_num > RANK_MAX)
        RankInit(&ranks);
    for (int i = 0; i < ranks.valid_num; ++i)
        ranks.data[i].name[NAME_LEN - 1] = '\0';

    HideCursor();
    for (;;)
    {
        MenuState choice = ChooseMenu();
        if (choice == MENU_EXIT)
            break;
        if (choice == MENU_START)
            RunGame(&ranks);
        else
        {
            ClearScreen();
            RankRender(&ranks);
            puts("ENTER / ESC: Menu");
            WaitForChoice();
        }
    }
    ClearScreen();
    RestoreDisplay();
    RestoreConsoleCursor();
    if (oldPage != 0)
        SetConsoleOutputCP(oldPage);
    return 0;
}
