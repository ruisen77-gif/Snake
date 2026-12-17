#include "game.h"
#include "menu.h"
#include "render.h"
#include "rank.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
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
static MenuState ChooseMenu(void)
{
    MenuState selection;
    MenuInit(&selection);
    MenuRender(selection);
    while (!MenuIsConfirmed())
    {
        fflush(stdout);
        Sleep(10);
        MenuState old = selection;
        MenuHandleInput(&selection, GetInput());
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
    printf("Length: %d   SPACE: Pause/Resume   ESC: Menu\n", game->snake.length);
    fflush(stdout);
}

/* 一次移动期间最多成功转向一次。暂停不会重置这个限制。 */
static void PlayRound(Game *game)
{
    int turned = 0;
    DrawFrame(game);
    DWORD lastMove = GetTickCount();
    while (game->state == STATE_PLAYING || game->state == STATE_PAUSED)
    {
        Sleep(10);
        InputKey key = GetInput();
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

int main(void)
{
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
    RestoreConsoleCursor();
    if (oldPage != 0)
        SetConsoleOutputCP(oldPage);
    return 0;
}
