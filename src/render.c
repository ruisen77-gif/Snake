#include "render.h"
#include "config.h"
#include "snake.h"
#include "food.h"
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "console.h"

// 控制台颜色设置，原来只有 map.c 里有，这里搬一份
static void SetRenderColor(WORD color)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

void RenderGame(const Game *game)
{
    if (game == NULL)
        return ;

    // 无论什么状态，先清屏
    ClearScreen();

    // 游戏结束：只打 GAME OVER
    if (game->state == STATE_GAMEOVER)
    {
        for (int y = 0; y < MAP_HEIGHT / 2; y++)
        {
            printf("\n");
        }
        int offset = (MAP_WIDTH - 9) / 2;
        for (int i = 0; i < offset; i++)
        {
            printf(" ");
        }
        printf("GAME OVER\n");
        return;
    }

    // 合并原 DrawMap 的带边框 + 彩色画面
    char map[MAP_HEIGHT][MAP_WIDTH];
    int x, y;

    // 1. 初始化空地
    for (y = 0; y < MAP_HEIGHT; y++)
        for (x = 0; x < MAP_WIDTH; x++)
            map[y][x] = ' ';

    // 2. 放蛇（'O' 蛇头，'o' 蛇身）
    if (game->snake.head != NULL)
    {
        const SnakeNode *cur = game->snake.head;
        while (cur != NULL)
        {
            if (cur->x >= 0 && cur->x < MAP_WIDTH &&
                cur->y >= 0 && cur->y < MAP_HEIGHT)
            {
                map[cur->y][cur->x] = (cur == game->snake.head) ? 'O' : 'o';
            }
            cur = cur->next;
        }
    }

    // 3. 放食物
    if (game->food.x >= 0 && game->food.x < MAP_WIDTH &&
        game->food.y >= 0 && game->food.y < MAP_HEIGHT)
    {
        map[game->food.y][game->food.x] = '*';
    }

    // 4. 顶部边框
    SetRenderColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    printf("\n+");
    for (x = 0; x < MAP_WIDTH; x++)
        printf("-");
    printf("+\n");

    // 5. 逐行输出（带颜色）
    for (y = 0; y < MAP_HEIGHT; y++)
    {
        SetRenderColor(FOREGROUND_RED | FOREGROUND_GREEN |
                       FOREGROUND_BLUE | FOREGROUND_INTENSITY);
        printf("|");

        for (x = 0; x < MAP_WIDTH; x++)
        {
            switch (map[y][x])
            {
                case 'O':   // 蛇头：亮绿
                    SetRenderColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
                    printf("O");
                    break;
                case 'o':   // 蛇身：普通绿
                    SetRenderColor(FOREGROUND_GREEN);
                    printf("o");
                    break;
                case '*':   // 食物：亮红
                    SetRenderColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
                    printf("*");
                    break;
                default:    // 空地：白色
                    SetRenderColor(FOREGROUND_RED | FOREGROUND_GREEN |
                                   FOREGROUND_BLUE);
                    printf(" ");
                    break;
            }
        }

        SetRenderColor(FOREGROUND_RED | FOREGROUND_GREEN |
                       FOREGROUND_BLUE | FOREGROUND_INTENSITY);
        printf("|\n");
    }

    // 6. 底部边框
    printf("+");
    for (x = 0; x < MAP_WIDTH; x++)
        printf("-");
    printf("+\n");

    // 7. 底部提示：分数 + 状态
    SetRenderColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    printf("Score: %d\n", game->score);
    if (game->state == STATE_PLAYING)
        printf("Playing");
    else if (game->state == STATE_PAUSED)
        printf("Paused");
    printf("\n");
}
