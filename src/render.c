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
#define WHITE_TEXT  (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)                          
#define FOOD_WHITE  (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY)   // 白色食物：亮白底
#define FOOD_RED    (BACKGROUND_RED | BACKGROUND_INTENSITY)                                        // 红色食物：亮红底
#define BAR_REMAINING BACKGROUND_RED                                                               // 进度条剩余部分：深红
#define BAR_ELAPSED \
    (BACKGROUND_RED | BACKGROUND_GREEN | \
     BACKGROUND_BLUE | BACKGROUND_INTENSITY)                                                       // 进度条已消耗部分：亮白色
#define BANNER_ATTR (BACKGROUND_RED | BACKGROUND_INTENSITY | WHITE_TEXT)                           // 结算横幅：红底白字
#define INFO_ATTR   (BACKGROUND_BLUE | BACKGROUND_INTENSITY | WHITE_TEXT)                          // 结算信息条：蓝底白字
/* 【修改】8.15 统一配色：整体背景黑色，普通边框/普通文字灰白，操作提示黄色 */
#define HINT_ATTR \
    (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)        // 操作提示：黄色
// 暂停、失败、胜利信息面板的颜色设置:
// 面板内部：黑底灰白字
#define PANEL_ATTR \
    WHITE_TEXT
// 面板边框：黑底灰白边框
#define PANEL_BORDER_ATTR \
    WHITE_TEXT
// 暂停标题颜色：黄色
#define PAUSE_TITLE_ATTR \
    (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)
// 游戏失败标题颜色：红色
#define GAMEOVER_TITLE_ATTR \
    (FOREGROUND_RED | FOREGROUND_INTENSITY)
// 游戏胜利标题颜色：亮绿色
#define WIN_TITLE_ATTR \
    (FOREGROUND_GREEN | FOREGROUND_INTENSITY)
// 操作提示颜色：黄色
#define PANEL_HINT_ATTR \
    (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)

#define OBSTACLE_ATTR (BACKGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)// 障碍物颜色：灰色背景

// 从指定列开始写一段 ASCII 文本，attr 为文字颜色
static void PutTextAt(CHAR_INFO *row, int col, const char *text, unsigned short attr)
{
    for (int i = 0; col + i < WIDTH && text[i]; ++i)
    {
        row[col + i].Char.UnicodeChar = (WCHAR)text[i];
        row[col + i].Attributes = attr;
    }
}


// 一个地图逻辑格占两列，左侧边框占一列，所以横向偏移是 1 + x * CELL_WIDTH

// 功能：在指定行写入宽字符，正确处理中文双列显示
// maxColumns：允许使用的最大控制台列数
// attr：文字颜色
static void PutWideTextAt(
    CHAR_INFO *row,
    int col,
    const wchar_t *text,
    int maxColumns,
    unsigned short attr)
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
        row[index].Attributes = attr;

        /* 中文字符占两列 */
        if (charWidth == 2)
        {
            row[index + 1].Char.UnicodeChar = L' ';
            row[index + 1].Attributes = attr;
        }

        used += charWidth;
    }
}


// >>> [新增]///
// 功能：计算宽字符串在控制台中的显示宽度
// 说明：ASCII 字符占一列，中文字符按两列计算
static int GetWideTextWidth(const wchar_t *text)
{
    int width = 0;

    // 防止传入空指针
    if (text == NULL)
        return 0;

    // 遍历字符串，累计每个字符占用的控制台列数
    for (int i = 0; text[i] != L'\0'; ++i)
    {
        width += (text[i] <= 127) ? 1 : 2;
    }

    return width;
}

// 功能：将宽字符串绘制到指定行的中间位置
// frame：当前游戏画面的字符缓冲区
// row：需要绘制的行号
// text：需要显示的宽字符串
// attr：文字和背景颜色
static void PutWideTextCenter(
    CHAR_INFO frame[][WIDTH],
    int row,
    const wchar_t *text,
    unsigned short attr)
{
    int width;
    int col;
    int used = 0;

    // 检查参数，避免访问无效的缓冲区
    if (frame == NULL || text == NULL ||
        row < 0 || row >= HEIGHT)
    {
        return;
    }

    // 计算字符串实际占用的控制台列数
    width = GetWideTextWidth(text);

    // 根据字符串宽度计算居中起始列
    col = (WIDTH - width) / 2;

    if (col < 0)
        col = 0;

    // 逐个字符写入缓冲区
    for (int i = 0; text[i] != L'\0'; ++i)
    {
        // ASCII 字符占一列，中文字符占两列
        int charWidth = (text[i] <= 127) ? 1 : 2;

        // 防止文字超出当前画面的右边界
        if (col + used + charWidth > WIDTH)
            break;

        // 写入当前字符
        frame[row][col + used].Char.UnicodeChar = text[i];
        frame[row][col + used].Attributes = attr;

        // 中文字符占两列，第二列填充空格
        if (charWidth == 2)
        {
            frame[row][col + used + 1].Char.UnicodeChar = L' ';
            frame[row][col + used + 1].Attributes = attr;
        }

        // 更新已经使用的列数
        used += charWidth;
    }
}

// 功能：绘制暂停、失败、胜利界面共用的信息面板
// 说明：面板居中显示，覆盖原地图的部分区域
//      面板内部统一使用蓝色背景，边框使用亮青色
static void FillStatePanel(CHAR_INFO frame[][WIDTH])
{
    // 设置面板的宽度和高度
    const int panelWidth = 54;
    const int panelHeight = 11;

    // 计算面板左上角坐标，使面板在画面中居中
    const int left = (WIDTH - panelWidth) / 2;
    const int top = (HEIGHT - panelHeight) / 2;

     // 遍历面板覆盖的所有字符位置
    for (int y = 0; y < panelHeight; ++y)
    {
        for (int x = 0; x < panelWidth; ++x)
        {
            int screenX = left + x;
            int screenY = top + y;
            int isTop = (y == 0);
            int isBottom = (y == panelHeight - 1);
            int isLeft = (x == 0);
            int isRight = (x == panelWidth - 1);

            // 先将面板位置的原有内容清空为空格
            frame[screenY][screenX].Char.UnicodeChar = L' ';

            // 【修改】边框完整画出 + - |，内部保持黑底
            if ((isTop || isBottom) && (isLeft || isRight))
            {
                frame[screenY][screenX].Char.UnicodeChar = L'+';
                frame[screenY][screenX].Attributes = PANEL_BORDER_ATTR;
            }
            else if (isTop || isBottom)
            {
                frame[screenY][screenX].Char.UnicodeChar = L'-';
                frame[screenY][screenX].Attributes = PANEL_BORDER_ATTR;
            }
            else if (isLeft || isRight)
            {
                frame[screenY][screenX].Char.UnicodeChar = L'|';
                frame[screenY][screenX].Attributes = PANEL_BORDER_ATTR;
            }
            else
            {
                // 面板内部：黑底灰白字
                frame[screenY][screenX].Attributes = PANEL_ATTR;
            }
        }
    }

}

/* 前置声明：DrawGameOverPanel 在上面调用，实际定义在 DrawBar 后面 */
static void DrawBigGameOverText(CHAR_INFO frame[][WIDTH], int topRow);

// 功能：绘制游戏暂停信息面板
// 说明：只负责显示暂停信息，不修改游戏状态
static void DrawPausePanel(
    CHAR_INFO frame[][WIDTH],
    const Game *game)
{
    // 用于保存格式化后的分数和长度
    wchar_t line[64];

    // 检查游戏对象是否有效
    if (game == NULL)
        return;

    // 计算面板顶部位置
    const int top = (HEIGHT - 11) / 2;

    // 绘制统一的面板背景和边框
    FillStatePanel(frame);

    // 第一行：暂停标题，使用黄色
    PutWideTextCenter(
        frame,
        top + 2,
        L"游戏暂停 / PAUSED",
        PAUSE_TITLE_ATTR
    );

    // 第二行：显示当前游戏分数
    swprintf(
        line,
        sizeof(line) / sizeof(line[0]),
        L"当前分数：%d",
        game->score
    );

    PutWideTextCenter(
        frame,
        top + 5,
        line,
        PANEL_ATTR
    );

    // 第三行：显示当前蛇身长度
    swprintf(
        line,
        sizeof(line) / sizeof(line[0]),
        L"当前长度：%d",
        game->snake.length
    );

    PutWideTextCenter(
        frame,
        top + 6,
        line,
        PANEL_ATTR
    );

    // 第四行：提示玩家按 Space 继续游戏
    PutWideTextCenter(
        frame,
        top + 8,
        L"Space 继续游戏",
        PANEL_HINT_ATTR
    );

    // 第五行：提示玩家按 Esc 返回主菜单
    PutWideTextCenter(
        frame,
        top + 9,
        L"Esc 返回主菜单",
        PANEL_HINT_ATTR
    );
}

// 功能：绘制游戏失败信息面板
// 说明：保留原来亮红点阵 GAME OVER 的醒目效果，并显示最终数据
static void DrawGameOverPanel(
    CHAR_INFO frame[][WIDTH],
    const Game *game)
{
    wchar_t line[64];
    int mid = HEIGHT / 2;

    if (game == NULL)
        return;

    /*  5x5 亮红点阵大标题，保持醒目的失败效果 */
    DrawBigGameOverText(frame, mid - 8);

    /* 普通大小的红色 GAME OVER 标题 */
    PutWideTextCenter(
        frame,
        mid + 2,
        L"游戏结束 / GAME OVER",
        GAMEOVER_TITLE_ATTR
    );

    /* 最终分数和长度 */
    swprintf(
        line,
        sizeof(line) / sizeof(line[0]),
        L"最终分数：%d   最终长度：%d",
        game->score,
        game->snake.length
    );
    PutWideTextCenter(frame, mid + 4, line, PANEL_ATTR);

    /* 当前地图 */
    swprintf(
        line,
        sizeof(line) / sizeof(line[0]),
        L"当前地图：%ls",
        GetMapName(game->map.mode)
    );
    PutWideTextCenter(frame, mid + 5, line, PANEL_ATTR);

    /* 操作提示：黄色 */
    PutWideTextCenter(
        frame,
        mid + 7,
        L"Enter 重新开始    Esc 返回主菜单",
        PANEL_HINT_ATTR
    );
}


// 功能：绘制游戏胜利信息面板
// 说明：显示最终分数、蛇身长度和当前地图
//      不负责重新开始游戏或返回主菜单
static void DrawWinPanel(
    CHAR_INFO frame[][WIDTH],
    const Game *game)
{
    // 保存格式化后的信息
    wchar_t line[64];

    // 检查游戏对象是否有效
    if (game == NULL)
        return;

    // 计算面板顶部位置
    const int top = (HEIGHT - 11) / 2;

    // 绘制统一面板背景
    FillStatePanel(frame);

    // 第一行：胜利标题，使用亮绿色
    PutWideTextCenter(
        frame,
        top + 1,
        L"游戏胜利 / YOU WIN",
        WIN_TITLE_ATTR
    );

    // 第二行：显示最终分数
    swprintf(
        line,
        sizeof(line) / sizeof(line[0]),
        L"最终分数：%d",
        game->score
    );

    PutWideTextCenter(
        frame,
        top + 4,
        line,
        PANEL_ATTR
    );

    // 第三行：显示最终蛇身长度
    swprintf(
        line,
        sizeof(line) / sizeof(line[0]),
        L"最终长度：%d",
        game->snake.length
    );

    PutWideTextCenter(
        frame,
        top + 5,
        line,
        PANEL_ATTR
    );

    // 第四行：显示当前地图名称
    swprintf(
        line,
        sizeof(line) / sizeof(line[0]),
        L"当前地图：%ls",
        GetMapName(game->map.mode)
    );

    PutWideTextCenter(
        frame,
        top + 6,
        line,
        PANEL_ATTR
    );

    // 第五行：提示按 Enter 再来一局
    PutWideTextCenter(
        frame,
        top + 8,
        L"Enter 再来一局",
        PANEL_HINT_ATTR
    );

    // 第六行：提示按 Esc 返回主菜单
    PutWideTextCenter(
        frame,
        top + 9,
        L"Esc 返回主菜单",
        PANEL_HINT_ATTR
    );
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

// 功能：在画面中绘制 5 行高的点阵大标题 "GAME OVER"
// 说明：每个字母 5x5 点阵，整体水平居中，亮红实心块，保持醒目的失败效果
static void DrawBigGameOverText(CHAR_INFO frame[][WIDTH], int topRow)
{
    static const char *glyph[9][5] = {
        {"#####", "#....", "#.###", "#...#", "#####"},  // G
        {".###.", "#...#", "#####", "#...#", "#...#"},  // A
        {"#...#", "##.##", "#.#.#", "#...#", "#...#"},  // M
        {"#####", "#....", "####.", "#....", "#####"},  // E
        {"     ", "     ", "     ", "     ", "     "},  // 空格
        {".###.", "#...#", "#...#", "#...#", ".###."},  // O
        {"#...#", "#...#", "#...#", ".#.#.", "..#.."},  // V
        {"#####", "#....", "####.", "#....", "#####"},  // E
        {"####.", "#...#", "####.", "#.#..", "#..#."}   // R
    };

    const int glyphW = 5;
    const int gapW   = 1;
    const int count  = 9;
    const int total  = count * glyphW + (count - 1) * gapW;
    int left = (WIDTH - total) / 2;

    if (left < 0)
        left = 0;

    for (int g = 0; g < count; ++g)
    {
        for (int r = 0; r < 5; ++r)
        {
            for (int c = 0; c < glyphW; ++c)
            {
                int row = topRow + r;
                int col = left + g * (glyphW + gapW) + c;

                if (row < 0 || row >= HEIGHT || col < 0 || col >= WIDTH)
                    continue;

                if (glyph[g][r][c] == '#')
                {
                    frame[row][col].Char.UnicodeChar = L' ';
                    frame[row][col].Attributes = BACKGROUND_RED | BACKGROUND_INTENSITY;
                }
            }
        }
    }
}


/*
 * 功能：根据游戏当前状态绘制对应的状态提示
 * 统一使用居中面板：暂停黄色标题、失败红色标题、胜利亮绿色标题，
 * 面板黑底灰白边框，操作提示黄色
 */
static void DrawStateBanner(
    CHAR_INFO frame[][WIDTH],
    const Game *game)
{
    // 游戏对象为空时直接返回
    if (game == NULL)
        return;

    // 根据游戏状态选择不同的界面
    switch (game->state)
    {
        case STATE_PAUSED:
            DrawPausePanel(frame, game);
            break;

        case STATE_GAMEOVER:
            DrawGameOverPanel(frame, game);
            break;

        case STATE_WIN:
            DrawWinPanel(frame, game);
            break;

        default:
            break;
    }
}


void RenderGame(const Game *game, const wchar_t *playerName)
{
    CHAR_INFO frame[HEIGHT][WIDTH];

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
    /* “玩家：”用灰白色，玩家名称用亮绿色 */
    {
        const wchar_t *shownName =
            (playerName != NULL && playerName[0] != L'\0')
            ? playerName : L"未知";
        unsigned short nameAttr =
            (playerName != NULL && playerName[0] != L'\0')
            ? (unsigned short)(FOREGROUND_GREEN | FOREGROUND_INTENSITY)
            : WHITE_TEXT;

        PutWideTextAt(frame[HEIGHT - 3], 0, L"玩家：", 6, WHITE_TEXT);
        PutWideTextAt(frame[HEIGHT - 3], 6, shownName, 28, nameAttr);
    }

    // 获取当前地图名称和难度，写入宽字符数组
    wchar_t mapInfo[32];

    swprintf(
        mapInfo,
        sizeof(mapInfo) / sizeof(mapInfo[0]),
        L"地图：%ls  LV%d",
        GetMapName(game->map.mode),
        game->difficulty
    );
    PutWideTextAt(
        frame[HEIGHT - 3],
        36,
        mapInfo,
        22,
        WHITE_TEXT
    );

    /* 【修改】保留原有操作快捷键提示，操作提示用黄色 */
    PutTextAt(
        frame[HEIGHT - 3],
        60,
        "SPACE:PAUSE ESC:MENU",
        HINT_ATTR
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
    PutWideTextAt(frame[HEIGHT - 2], 0, scoreInfo, 14, WHITE_TEXT);
    PutWideTextAt(frame[HEIGHT - 2], 16, lengthInfo, 12, WHITE_TEXT);
    PutWideTextAt(frame[HEIGHT - 2], 30, levelInfo, 12, WHITE_TEXT);
    PutWideTextAt(frame[HEIGHT - 2], 44, speedInfo, 16, WHITE_TEXT);
    PutWideTextAt(frame[HEIGHT - 2], 62, bonusInfo, 18, WHITE_TEXT);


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
