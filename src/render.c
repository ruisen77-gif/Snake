#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "config.h"
#include "render.h"
#include "console.h"
#include "map.h"
#include <wchar.h>

// 画面尺寸沿用 console.h 的宏，保证和队长的窗口大小、居中算法完全一致
#define WIDTH  FRAME_COLS
#define HEIGHT FRAME_ROWS

// ---------- 颜色常量 ----------
#define WHITE_TEXT  (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)                          // 普通白字
#define FOOD_WHITE  (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY)   // 白色食物：亮白底
#define FOOD_RED    (BACKGROUND_RED | BACKGROUND_INTENSITY)                                        // 红色食物：亮红底
#define BAR_REMAINING BACKGROUND_RED                                                               // 进度条剩余部分：深红
#define BAR_ELAPSED \
    (BACKGROUND_RED | BACKGROUND_GREEN | \
     BACKGROUND_BLUE | BACKGROUND_INTENSITY)                                                       // 进度条已消耗部分：亮白色
#define BANNER_ATTR (BACKGROUND_RED | BACKGROUND_INTENSITY | WHITE_TEXT)                           // 结算横幅：红底白字
#define INFO_ATTR   (BACKGROUND_BLUE | BACKGROUND_INTENSITY | WHITE_TEXT)                          // 结算信息条：蓝底白字
#define OBSTACLE_ATTR (BACKGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)// 障碍物颜色：灰色背景

// 从指定列开始写一段 ASCII 文本
static void PutTextAt(CHAR_INFO *row, int col, const char *text)
{
    for (int i = 0; col + i < WIDTH && text[i]; ++i)
    {
        row[col + i].Char.UnicodeChar = (WCHAR)text[i];
        row[col + i].Attributes = WHITE_TEXT;
    }
}

// 右对齐写一段文本，用于右下角的操作提示
static void PutTextRight(CHAR_INFO *row, const char *text)
{
    int len = (int)strlen(text);
    int col = WIDTH - len;
    if (col < 0)
        col = 0;
    PutTextAt(row, col, text);
}

// 居中写一段文本，attr 决定底色，用于结算横幅和信息条
static void PutTextCenter(CHAR_INFO frame[][WIDTH], int row, const char *text, unsigned short attr)
{
    int len = (int)strlen(text);
    int col = (WIDTH - len) / 2;
    if (col < 0)
        col = 0;
    for (int i = 0; i < len && col + i < WIDTH; ++i)
    {
        frame[row][col + i].Char.UnicodeChar = (WCHAR)text[i];
        frame[row][col + i].Attributes = attr;
    }
}

// 一个地图逻辑格占两列，左侧边框占一列，所以横向偏移是 1 + x * CELL_WIDTH

// 功能：在指定行写入宽字符，正确处理中文双列显示
// maxColumns：允许使用的最大控制台列数
static void PutWideTextAt(
    CHAR_INFO *row,
    int col,
    const wchar_t *text,
    int maxColumns)
{
    int used = 0;

    if (row == NULL || text == NULL ||
        col < 0 || maxColumns <= 0)
    {
        return;
    }

    for (int i = 0; text[i] != L'\0'; ++i)
    {
        int charWidth = (text[i] <= 127) ? 1 : 2;

        if (used + charWidth > maxColumns ||
            col + used + charWidth > WIDTH)
        {
            break;
        }

        int index = col + used;

        row[index].Char.UnicodeChar = text[i];
        row[index].Attributes = WHITE_TEXT;

        /* 中文字符占两列 */
        if (charWidth == 2)
        {
            row[index + 1].Char.UnicodeChar = L' ';
            row[index + 1].Attributes = WHITE_TEXT;
        }

        used += charWidth;
    }
}
static void DrawCell(CHAR_INFO frame[][WIDTH], int x, int y, unsigned short color)
{
    if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT)
        return;
    int left = 1 + x * CELL_WIDTH;
    for (int i = 0; i < CELL_WIDTH; ++i)
    {
        frame[y + 1][left + i].Char.UnicodeChar = L' ';
        frame[y + 1][left + i].Attributes = color;
    }
}

// 绘制当前地图中的障碍物
// 每个障碍物逻辑格仍然占用两个控制台字符
static void DrawObstacles(CHAR_INFO frame[][WIDTH],
                          const GameMap *map)
{
    int x, y;

    if (map == NULL)
        return;

    for (y = 0; y < MAP_HEIGHT; ++y)
    {
        for (x = 0; x < MAP_WIDTH; ++x)
        {
            if (map->obstacle[y][x])
            {
                DrawCell(frame, x, y, OBSTACLE_ATTR);
            }
        }
    }
}

// 功能：绘制红色食物剩余时间进度条
static void DrawBar(CHAR_INFO frame[][WIDTH], const Game *game)
{
    int filled;

    if (game == NULL)
    {
        return;
    }

    /* 没有红色食物时，清除整条进度条 */
    if (game->redMs <= 0)
    {
        for (int x = 0; x < WIDTH; ++x)
        {
            frame[HEIGHT - 1][x].Char.UnicodeChar = L' ';
            frame[HEIGHT - 1][x].Attributes = WHITE_TEXT;
        }

        return;
    }

    /* 计算剩余时间对应的进度条长度 */
    filled = (int)(
        (long long)game->redMs * WIDTH / RED_MS
    );

    /* 限制进度条范围 */
    if (filled > WIDTH)
    {
        filled = WIDTH;
    }

    if (filled < 0)
    {
        filled = 0;
    }

    /* 剩余部分深红，已消耗部分白色 */
    for (int x = 0; x < WIDTH; ++x)
    {
        frame[HEIGHT - 1][x].Char.UnicodeChar = L' ';

        frame[HEIGHT - 1][x].Attributes =
            (x < filled) ? BAR_REMAINING : BAR_ELAPSED;
    }
}

// 暂停 / 结束时的居中提示，画在地图中间，不破坏地图内容
static void DrawStateBanner(CHAR_INFO frame[][WIDTH], const Game *game)
{
    char line[96];
    int mid = HEIGHT / 2;                                            // 画面垂直中线

    if (game->state == STATE_WIN || game->state == STATE_GAMEOVER)
    {
        // 第一行：胜负横幅
        PutTextCenter(frame, mid - 1,
                      game->state == STATE_WIN ? "        YOU WIN        " : "       GAME OVER       ",
                      BANNER_ATTR);

        // 第二行：本局成绩
        snprintf(line, sizeof line, "  SCORE %d   LEN %d   %s   LV%d  ",
                 game->score, game->snake.length, MapName((int)game->snake.mode), game->difficulty);
        PutTextCenter(frame, mid, line, INFO_ATTR);

        // 第三行：下一步操作（主循环里的 WaitResult 负责真正等待按键）
        PutTextCenter(frame, mid + 1, "  ENTER restart    ESC menu  ", INFO_ATTR);
    }
    else if (game->state == STATE_PAUSED)
    {
        PutTextCenter(frame, mid, "  PAUSE  ", BANNER_ATTR);
    }
}

void RenderGame(const Game *game, const wchar_t *playerName)
{
    CHAR_INFO frame[HEIGHT][WIDTH];

    wchar_t playerInfo[48];
    wchar_t scoreInfo[32];
    wchar_t lengthInfo[32];
    wchar_t levelInfo[32];
    wchar_t speedInfo[32];
    wchar_t bonusInfo[32];

    int x, y;

    if (!game)
        return;

    // 1. 整屏先填空格，上一帧的蛇尾、变短的数字都会被自然覆盖
    for (y = 0; y < HEIGHT; ++y)
    {
        for (x = 0; x < WIDTH; ++x)
        {
            frame[y][x].Char.UnicodeChar = L' ';
            frame[y][x].Attributes = WHITE_TEXT;
        }
    }

    // 2. 边框：左右竖线，上下横线，四角用 +
    for (y = 0; y <= MAP_HEIGHT + 1; ++y)
    {
        for (x = 0; x < WIDTH; ++x)
        {
            int side = (x == 0 || x == WIDTH - 1);

            if (y == 0 || y == MAP_HEIGHT + 1)
                frame[y][x].Char.UnicodeChar = side ? L'+' : L'-';
            else if (side)
                frame[y][x].Char.UnicodeChar = L'|';
        }
    }

    
    // 3. 绘制当前地图的障碍物
    // 必须在食物和蛇之前绘制，避免覆盖食物或蛇的显示
    DrawObstacles(frame, &game->map);

    // 4. 白色食物：始终存在
    DrawCell(frame, game->food.x, game->food.y, FOOD_WHITE);

    // 5. 红色食物：只有 redMs > 0 才画
    // 超时后 redMs 置 0，这里自然就不画了
    if (game->redMs > 0)
        DrawCell(frame, game->red.x, game->red.y, FOOD_RED);

    // 6. 蛇：头亮绿，身体暗绿
    for (const SnakeNode *p = game->snake.head; p; p = p->next)
    {
        int head = (p == game->snake.head);

        DrawCell(frame, p->x, p->y,
                 BACKGROUND_GREEN | (head ? BACKGROUND_INTENSITY : 0));
    }

    // 7. 中文状态栏：分两行显示，避免信息拥挤

    /* 第一行：玩家、地图、操作提示 */
    wprintf(
       playerInfo,
       sizeof(playerInfo) / sizeof(playerInfo[0]),
       L"玩家：%.20ls",
       playerName != NULL ? playerName : L"未知"
    );

    utWideTextAt(
       frame[HEIGHT - 3],
       0,
        playerInfo,
        34
    );

    wchar_t mapInfo[32];

    swprintf(
        mapInfo,
        sizeof(mapInfo) / sizeof(mapInfo[0]),
        L"地图：%ls",
        GetMapName(game->map.mode)
    );

    PutWideTextAt(
        frame[HEIGHT - 3],
        36,
        mapInfo,
        22
    );

    /* 保留原有操作快捷键提示 */
    PutTextAt(
        frame[HEIGHT - 3],
        60,
        "SPACE:PAUSE ESC:MENU"
    );

    /* 第二行：分数、长度、档位、移动间隔、奖励 */
    swprintf(scoreInfo, 32, L"分数：%d", game->score);
    swprintf(lengthInfo, 32, L"长度：%d", game->snake.length);
    swprintf(levelInfo, 32, L"档位：%d", game->difficulty);
    swprintf(speedInfo, 32, L"间隔：%d ms", game->speed);

    if (game->redMs > 0)
    {
        swprintf(
        bonusInfo,
            32,
            L"奖励：+%d",
            RedPoints(game->redMs)
        );
    }
    else
    {
        swprintf(bonusInfo, 32, L"奖励：--");
    }

    /* 各字段使用独立区域，避免相互覆盖 */
    PutWideTextAt(frame[HEIGHT - 2], 0, scoreInfo, 14);
    PutWideTextAt(frame[HEIGHT - 2], 16, lengthInfo, 12);
    PutWideTextAt(frame[HEIGHT - 2], 30, levelInfo, 12);
    PutWideTextAt(frame[HEIGHT - 2], 44, speedInfo, 16);
    PutWideTextAt(frame[HEIGHT - 2], 62, bonusInfo, 18);

    // 最底一行画红色倒计时进度条
    DrawBar(frame, game);

    // 暂停 / 结算的居中提示
    DrawStateBanner(frame, game);

    // 8. 一次性写整块画面：不移动光标、不触发换行滚屏
    COORD size = {WIDTH, HEIGHT};
    COORD origin = {0, 0};

    int left, top;

    FramePosition(&left, &top);                                      // 由 console.c 计算居中的左上角

    SMALL_RECT rect = {
        left,
        top,
        left + WIDTH - 1,
        top + HEIGHT - 1
    };

    if (!WriteConsoleOutputW(GetStdHandle(STD_OUTPUT_HANDLE),
                             &frame[0][0], size, origin, &rect))
    {
        static int warned = 0;

        if (!warned)
        {
            fprintf(stderr, "Console write failed (%lu)\n",
                    (unsigned long)GetLastError());

            warned = 1;
        }
    }
}
