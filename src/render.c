#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "config.h"
#include "render.h"
#include "console.h"
#include "map.h"

// 画面尺寸沿用 console.h 的宏，保证和队长的窗口大小、居中算法完全一致
#define WIDTH  FRAME_COLS
#define HEIGHT FRAME_ROWS

// ---------- 颜色常量 ----------
#define WHITE_TEXT  (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)                          // 普通白字
#define FOOD_WHITE  (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY)   // 白色食物：亮白底
#define FOOD_RED    (BACKGROUND_RED | BACKGROUND_INTENSITY)                                        // 红色食物：亮红底
#define BAR_USED    (BACKGROUND_RED | BACKGROUND_INTENSITY)                                        // 进度条已消耗部分：亮红
#define BAR_REST    (BACKGROUND_RED)                                                               // 进度条剩余部分：暗红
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

// 地图编号转 ASCII 名称
// 使用 map.h 中实际定义的六种 MapMode
static const char *MapName(MapMode mode)
{
    switch (mode)
    {
        case CLASSIC:
            return "CLASSIC";

        case WRAP:
            return "WRAP";

        case ISLAND:
            return "ISLAND";

        case TOWER:
            return "TOWER";

        case CORRIDOR:
            return "CORRIDOR";

        case CROSSROAD:
            return "CROSSROAD";

        default:
            return "UNKNOWN";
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

// 底部红色倒计时进度条：按 redMs / RED_MS 的比例把整行涂满
static void DrawBar(CHAR_INFO frame[][WIDTH], const Game *game)
{
    int filled, x;

    if (game->redMs <= 0)
        return;                                                     // 没有红食物，整行保持空白

    filled = (int)((long long)game->redMs * WIDTH / RED_MS);         // 乘完再除，先用 long long 防止溢出
    if (filled > WIDTH)
        filled = WIDTH;                                              // 夹紧，越界时也不会写坏画面
    if (filled < 0)
        filled = 0;

    for (x = 0; x < WIDTH; ++x)
        frame[HEIGHT - 1][x].Attributes = (x < filled) ? BAR_USED : BAR_REST;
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

void RenderGame(const Game *game)
{
    CHAR_INFO frame[HEIGHT][WIDTH];
    GameMap map;

    char status[96];
    int x, y;

    if (!game)
        return;

    
    // 根据当前蛇的地图模式初始化地图数据
    // 获取当前地图的障碍物布局，不修改原有游戏数据
    InitMap(&map, game->snake.mode);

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
    DrawObstacles(frame, &map);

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

    // 7. 状态行：分数 / 长度 / 地图 / 难度 / 速度
    snprintf(status, sizeof status, "SCORE %d  LEN %d  %s  LV%d  %dMS",
             game->score, game->snake.length,
             MapName(game->snake.mode),
             game->difficulty, game->speed);

    // 红食物在场时，把“现在吃掉能得多少分”也显示出来
    if (game->redMs > 0)
    {
        char red[32];

        snprintf(red, sizeof red, "   RED +%d", RedPoints(game->redMs));

        strncat(status, red, sizeof(status) - strlen(status) - 1);
    }

    PutTextAt(frame[HEIGHT - 2], 0, status);

    // 右下角操作提示
    PutTextRight(frame[HEIGHT - 2], "SPACE:PAUSE  ESC:MENU");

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
