#include <stdio.h>
#include <windows.h>
#include "config.h"
#include "render.h"
#include "console.h"

#define WIDTH FRAME_COLS
#define HEIGHT FRAME_ROWS
#define WHITE_TEXT (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)

/* 缓冲区先填空格，旧蛇尾和较长的状态文字都会被覆盖。 */
static void PutText(CHAR_INFO *row, const char *text)
{
    for (int x = 0; x < WIDTH && text[x]; ++x)
        row[x].Char.UnicodeChar = (WCHAR)text[x];
}

/* 一个逻辑格占两列，左侧边框占一列。 */
static void DrawCell(CHAR_INFO frame[][WIDTH], int x, int y, unsigned short color)
{
    if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT)
        return;
    int left = 1 + x * CELL_WIDTH;
    for (int i = 0; i < CELL_WIDTH; ++i)
    {
        frame[y + 1][left + i].Char.UnicodeChar = ' ';
        frame[y + 1][left + i].Attributes = color;
    }
}

void RenderGame(const Game *game)
{
    if (!game)
        return;
    if (game->state == STATE_GAMEOVER)
    {
        ClearScreen();
        printf("\n%*sGAME OVER\n", (WIDTH - 9) / 2, "");
        return;
    }

    CHAR_INFO frame[HEIGHT][WIDTH];
    for (int y = 0; y < HEIGHT; ++y)
    {
        for (int x = 0; x < WIDTH; ++x)
        {
            int side = x == 0 || x == WIDTH - 1;
            WCHAR ch = ' ';
            if (y == 0 || y == MAP_HEIGHT + 1)
                ch = side ? '+' : '-';
            else if (side && y <= MAP_HEIGHT)
                ch = '|';
            frame[y][x].Char.UnicodeChar = ch;
            frame[y][x].Attributes = WHITE_TEXT;
        }
    }

    DrawCell(frame, game->food.x, game->food.y,
             BACKGROUND_RED | BACKGROUND_INTENSITY);
    for (const SnakeNode *p = game->snake.head; p; p = p->next)
    {
        int head = p == game->snake.head;
        DrawCell(frame, p->x, p->y,
                 BACKGROUND_GREEN | (head ? BACKGROUND_INTENSITY : 0));
    }

    char status[80];
    snprintf(status, sizeof status, "Score: %d  Length: %d  %s",
             game->score, game->snake.length,
             game->state == STATE_PAUSED ? "Paused" : "Playing");
    PutText(frame[HEIGHT-2], status);
    snprintf(status, sizeof status, "SPACE: Pause/Resume  ESC: Menu  %s", DisplayHint());
    PutText(frame[HEIGHT-1], status);

    /* 一次写入地图、颜色和提示，不移动光标，不触发换行滚屏。 */
    COORD size = {WIDTH, HEIGHT}, origin = {0, 0};
    int x, y;
    FramePosition(&x, &y);
    SMALL_RECT rect = {x, y, x + WIDTH-1, y + HEIGHT-1};
    if (!WriteConsoleOutputW(GetStdHandle(STD_OUTPUT_HANDLE),
                             &frame[0][0], size, origin, &rect))
    {
        static int warned = 0;
        if (!warned)
            fprintf(stderr, "Console write failed (%lu)\n", (unsigned long)GetLastError());
        warned = 1;
    }
}
