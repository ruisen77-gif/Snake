#include <windows.h>
#include <stdio.h>
#include <wchar.h>

#include "setting.h"
#include "config.h"
#include "console.h"
#include "input.h"
#include "rank.h"
<<<<<<< HEAD

/* ================= 设置界面配置 ================= */


// 六张地图的显示名称
// 内部编号保持与地图数组下标一致
static const wchar_t *g_mapNames[6] =
{
    L"方寸围城",
    L"环游原野",
    L"四角群岛",
    L"双塔长廊",
    L"折角回廊",
    L"交错栈道"
};

// 五档速度对应的初始移动间隔
static const int g_speedValues[5] =
{
    280, 240, 200, 160, 120
};

// 地图卡片坐标
#define CARD_WIDTH  16
#define CARD_HEIGHT 8
=======
#include "map.h"
#include "game.h"
#include "sound.h"

/* ================= 设置界面配置 ================= */

/* 地图卡片尺寸 */
#define CARD_WIDTH  16
#define CARD_HEIGHT 9

/* 地图缩略图尺寸 */
#define PREVIEW_WIDTH  14
#define PREVIEW_HEIGHT 5

/* ================= 排行榜布局 ================= */

#define RANK_X       55
#define RANK_Y       3
#define RANK_WIDTH   28
#define RANK_HEIGHT  18

/* ================= 开始按钮布局 ================= */

#define START_X      59
#define START_Y      23
#define START_WIDTH  20
#define START_HEIGHT 3

/* ================= 设置界面整体布局 ================= */

/* 原始布局占用范围：第2～82列，第0～26行 */
#define SETTING_LEFT    2
#define SETTING_TOP     0

#define SETTING_WIDTH   81
#define SETTING_HEIGHT  27

/* ================= 速度条布局 ================= */

/* 速度条起始坐标 */
#define SPEED_X 2
#define SPEED_Y 23

/* 每个色块的宽度 */
#define SPEED_BLOCK_WIDTH 9

/* 每个色块的高度 */
#define SPEED_BLOCK_HEIGHT 1

/* 色块之间的间距 */
#define SPEED_GAP 1

/* 速度档位数量 */
#define SPEED_COUNT (LEVEL_MAX - LEVEL_MIN + 1)

/* 已选中的色块：亮绿色 */
#define SPEED_ACTIVE \
    (BACKGROUND_GREEN | BACKGROUND_INTENSITY)

/* 未选中的色块：灰色 */
#define SPEED_INACTIVE BACKGROUND_INTENSITY
>>>>>>> main

static const int g_cardX[3] = { 2, 19, 36 };
static const int g_cardY[2] = { 3, 12 };

// 当前选择状态
static int g_selectedMap = 0;
static int g_selectedLevel = 3;

// 当前排行榜
static RankTable g_settingRank;

// 当前控制台可视区域
static SMALL_RECT g_view;

<<<<<<< HEAD
=======
/* 设置界面水平偏移量 */
static int g_offsetX = 0;

/* 设置界面垂直偏移量 */
static int g_offsetY = 0;

>>>>>>> main
/* ================= 控制台绘制工具 ================= */

// 设置文字颜色
static void SetColor(WORD color)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    SetConsoleTextAttribute(output, color);
}

<<<<<<< HEAD
// 在指定位置输出宽字符
// 坐标以控制台当前可视区域左上角为原点
static void PutText(int x, int y, const wchar_t *str)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos;
    DWORD written;

    if (str == NULL)
        return;

    pos.X = (SHORT)(g_view.Left + x);
    pos.Y = (SHORT)(g_view.Top + y);

    if (pos.X < 0 || pos.Y < 0)
        return;

    if (!SetConsoleCursorPosition(output, pos))
        return;

    WriteConsoleW(
        output,
        str,
        (DWORD)wcslen(str),
=======
/*
 * 功能：在指定逻辑坐标输出文本
 * 自动应用设置界面的居中偏移量
 */
static void PutText(int x, int y, const wchar_t *str)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    COORD pos;

    DWORD written;

    /* 检查字符串 */
    if (str == NULL)
    {
        return;
    }

    /* 应用居中偏移量 */
    int drawX = x + g_offsetX;
    int drawY = y + g_offsetY;

    /* 获取可见窗口尺寸 */
    int width = g_view.Right - g_view.Left + 1;
    int height = g_view.Bottom - g_view.Top + 1;

    /* 防止起始坐标越界 */
    if (drawX < 0 || drawX >= width ||
        drawY < 0 || drawY >= height)
    {
        return;
    }

    /* 计算本行还可以显示多少列 */
    int available = width - drawX;

    int cells = 0;
    int count = 0;

    /* 限制输出宽度，避免文字自动换行 */
    while (str[count] != L'\0')
    {
        int charWidth =
            (str[count] <= 127) ? 1 : 2;

        if (cells + charWidth > available)
        {
            break;
        }

        cells += charWidth;

        count++;
    }

    if (count == 0)
    {
        return;
    }

    /* 转换成控制台缓冲区坐标 */
    pos.X = (SHORT)(g_view.Left + drawX);
    pos.Y = (SHORT)(g_view.Top + drawY);

    /* 设置输出位置 */
    if (!SetConsoleCursorPosition(output, pos))
    {
        return;
    }

    /* 输出宽字符文本 */
    WriteConsoleW(
        output,
        str,
        (DWORD)count,
>>>>>>> main
        &written,
        NULL
    );
}

<<<<<<< HEAD
// 获取当前控制台可视区域
static int UpdateView(void)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;

    if (!GetConsoleScreenBufferInfo(output, &info))
        return 0;

    g_view = info.srWindow;

    return 1;
}

=======
/*
 * 功能：获取当前控制台可见区域
 * 并计算设置界面的居中偏移量
 */
static int UpdateView(void)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    CONSOLE_SCREEN_BUFFER_INFO info;

    /* 获取控制台信息 */
    if (!GetConsoleScreenBufferInfo(output, &info))
    {
        return 0;
    }

    /* 保存可见窗口区域 */
    g_view = info.srWindow;

    /* 计算窗口宽度和高度 */
    int width = g_view.Right - g_view.Left + 1;

    int height = g_view.Bottom - g_view.Top + 1;

    /* 计算水平居中偏移量 */
    if (width >= SETTING_WIDTH)
    {
        g_offsetX = (width - SETTING_WIDTH) / 2
                    - SETTING_LEFT;
    }
    else
    {
        g_offsetX = -SETTING_LEFT;
    }

    /* 计算垂直居中偏移量 */
    if (height >= SETTING_HEIGHT)
    {
        g_offsetY = (height - SETTING_HEIGHT) / 2
                    - SETTING_TOP;
    }
    else
    {
        g_offsetY = -SETTING_TOP;
    }

    return 1;
}
>>>>>>> main
/* ================= 排行榜处理 ================= */

// 根据当前选择的地图加载排行榜
static void LoadSettingRank(int mapIndex)
{
    RankInit(&g_settingRank);

    // 当前旧版排行榜只支持两张地图
    // 新增地图等待 rank.c 升级后接入
    if (mapIndex >= 0 && mapIndex < RANK_MAP_COUNT)
    {
        RankLoad(
            &g_settingRank,
            RankFileForMap(mapIndex)
        );
    }
}

<<<<<<< HEAD
// 绘制右侧排行榜
=======
/*
 * 功能：绘制矩形边框
 *
 * x、y：左上角坐标
 * width：边框宽度
 * height：边框高度
 * color：边框颜色
 */
static void DrawBox(int x, int y,
                    int width, int height,
                    WORD color)
{
    wchar_t line[128];

    /* 检查边框尺寸 */
    if (width < 2 || width >= 128 || height < 2)
    {
        return;
    }

    /* 设置边框颜色 */
    SetColor(color);

    /* 构造横向边框 */
    line[0] = L'+';

    for (int i = 1; i < width - 1; i++)
    {
        line[i] = L'-';
    }

    line[width - 1] = L'+';

    line[width] = L'\0';

    /* 绘制顶部边框 */
    PutText(x, y, line);

    /* 绘制底部边框 */
    PutText(x, y + height - 1, line);

    /* 绘制左右边框 */
    for (int i = 1; i < height - 1; i++)
    {
        PutText(x, y + i, L"|");

        PutText(x + width - 1,
                y + i,
                L"|");
    }

    /* 恢复默认颜色 */
    SetColor(7);
}

/*
 * 功能：根据控制台显示宽度截取玩家名称
 *
 * 常用中文字符按2列计算
 * ASCII字符按1列计算
 */
static void FormatRankName(wchar_t *dest,
                           int capacity,
                           const wchar_t *name,
                           int maxWidth)
{
    int width = 0;
    int i = 0;

    if (dest == NULL || capacity <= 0)
    {
        return;
    }

    dest[0] = L'\0';

    if (name == NULL)
    {
        return;
    }

    while (i < capacity - 1 && name[i] != L'\0')
    {
        int charWidth;

        /* 估算字符显示宽度 */
        charWidth = (name[i] <= 127) ? 1 : 2;

        /* 超出显示范围则停止 */
        if (width + charWidth > maxWidth)
        {
            break;
        }

        dest[i] = name[i];

        width += charWidth;

        i++;
    }

    /* 添加字符串结束标志 */
    dest[i] = L'\0';
}

/*
 * 功能：绘制设置界面右侧排行榜
 */
>>>>>>> main
static void RenderSettingRank(void)
{
    wchar_t line[128];

<<<<<<< HEAD
    int x = 55;
    int y = 3;

    SetColor(11);

    PutText(x, y++, L"+--------------------------+");
    PutText(x, y++, L"|       当前地图 TOP10      |");
    PutText(x, y++, L"+--------------------------+");

    SetColor(7);
=======
    wchar_t name[NAME_LEN];

    int x = RANK_X;
    int y = RANK_Y;

    /* ================= 外部边框 ================= */

    DrawBox(x, y,
            RANK_WIDTH,
            RANK_HEIGHT,
            11);

    /* ================= 排行榜标题 ================= */

    SetColor(11);

    PutText(x + 7, y + 1,
            L"当前地图 TOP10");

    PutText(x + 1, y + 2,
            L"--------------------------");

    /* ================= 当前地图 ================= */

    SetColor(14);
>>>>>>> main

    swprintf(
        line,
        128,
<<<<<<< HEAD
        L"| 地图：%ls",
        g_mapNames[g_selectedMap]
    );

    PutText(x, y++, line);

    PutText(x, y++, L"| 排名     玩家       分数");
    PutText(x, y++, L"|--------------------------");

    for (int i = 0; i < RANK_MAX; i++)
    {
        if (i < g_settingRank.valid_num)
        {
            swprintf(
                line,
                128,
                L"| %02d       %-8ls %5d",
                i + 1,
                g_settingRank.data[i].name,
                g_settingRank.data[i].score
            );
        }
        else
        {
            swprintf(
                line,
                128,
                L"| %02d       --------      0",
                i + 1
            );
        }

        PutText(x, y++, line);
    }

    SetColor(11);
    PutText(x, y, L"+--------------------------+");

=======
        L"地图：%ls",
        GetMapName((MapMode)g_selectedMap)
    );

    PutText(x + 7, y + 3, line);

    /* ================= 表头 ================= */

    SetColor(7);

    PutText(x + 2,  y + 4, L"排名");

    PutText(x + 10, y + 4, L"玩家");

    PutText(x + 21, y + 4, L"分数");

    SetColor(11);

    PutText(x + 1, y + 5,
            L"--------------------------");

    /* ================= 排行榜数据 ================= */

    for (int i = 0; i < RANK_MAX; i++)
    {
        int row = y + 6 + i;

        /* 前三名使用特殊颜色 */
        if (i == 0)
        {
            SetColor(14);     // 第一名：黄色
        }
        else if (i == 1)
        {
            SetColor(15);     // 第二名：亮白色
        }
        else if (i == 2)
        {
            SetColor(6);      // 第三名：暗黄色
        }
        else
        {
            SetColor(7);      // 其他名次
        }

        /* 绘制排名 */
        swprintf(line, 128, L"%02d", i + 1);

        PutText(x + 3, row, line);

        /* 判断当前排名是否有记录 */
        if (i < g_settingRank.valid_num)
        {
            /* 截取玩家名称 */
            FormatRankName(
                name,
                NAME_LEN,
                g_settingRank.data[i].name,
                10
            );

            /* 绘制玩家名称 */
            PutText(x + 8, row, name);

            /* 绘制分数 */
            swprintf(
                line,
                128,
                L"%6d",
                g_settingRank.data[i].score
            );

            PutText(x + 20, row, line);
        }
        else
        {
            /* 暂无成绩 */
            SetColor(8);

            PutText(x + 9, row, L"--------");

            PutText(x + 25, row, L"0");
        }
    }

    /* ================= 底部装饰 ================= */

    SetColor(11);

    PutText(x + 1, y + 16,
            L"--------------------------");

    /* 恢复默认颜色 */
>>>>>>> main
    SetColor(7);
}

/* ================= 地图卡片绘制 ================= */

<<<<<<< HEAD
// 绘制单张地图卡片
static void RenderMapCard(int index)
{
    int row = index / 3;
    int col = index % 3;

    int x = g_cardX[col];
    int y = g_cardY[row];

    int selected = (index == g_selectedMap);

    wchar_t title[64];

    WORD normalColor = 7;
    WORD selectedColor = 10;

    SetColor(selected ? selectedColor : normalColor);

    // 上边框
    PutText(x, y, L"+--------------+");

    // 地图名称：卡片宽度为16个控制台显示列
    // 中文字符占两列，因此不能直接使用 %-10ls 控制显示宽度
    swprintf(
        title,
        64,
        L"|%02d %ls  |",
        index + 1,
        g_mapNames[index]
    );

PutText(x, y + 1, title);

    // 中间预览区域
    PutText(x, y + 2, L"|              |");
    PutText(x, y + 3, L"|              |");

    // 地图预览暂时使用占位文字
    PutText(x + 1, y + 2, L"地图预览待接入");

    PutText(x, y + 4, L"|              |");

    if (index == 0)
    {
        PutText(x + 1, y + 5, L"边界致命");
    }
    else
    {
        PutText(x + 1, y + 5, L"允许穿墙");
    }

    PutText(x, y + 6, L"+--------------+");

=======
/*
 * 功能：判断缩略图中的一个区域
 * 是否包含实际地图中的障碍物
 *
 * px：缩略图横坐标
 * py：缩略图纵坐标
 */
static int PreviewHasObstacle(const GameMap *map,
                              int px, int py)
{
    int startX, endX;
    int startY, endY;

    /* 计算对应的实际地图坐标范围 */
    startX = px * MAP_WIDTH / PREVIEW_WIDTH;

    endX = (px + 1) * MAP_WIDTH / PREVIEW_WIDTH;

    startY = py * MAP_HEIGHT / PREVIEW_HEIGHT;

    endY = (py + 1) * MAP_HEIGHT / PREVIEW_HEIGHT;

    /* 遍历对应区域 */
    for (int y = startY; y < endY; y++)
    {
        for (int x = startX; x < endX; x++)
        {
            /* 区域中存在障碍物 */
            if (IsObstacle(map, x, y))
            {
                return 1;
            }
        }
    }

    /* 当前区域没有障碍物 */
    return 0;
}

/*
 * 功能：绘制地图缩略图
 *
 * x、y：缩略图左上角坐标
 * map：实际地图数据
 * selected：当前地图是否被选中
 */
static void RenderMapPreview(int x, int y,
                             const GameMap *map,
                             int selected)
{
    /* 空地颜色：黑色背景 */
    WORD emptyColor = 7;

    /* 障碍物颜色 */
    WORD obstacleColor = selected
        ? BACKGROUND_GREEN
        : BACKGROUND_INTENSITY;

    /* 遍历缩略图 */
    for (int py = 0; py < PREVIEW_HEIGHT; py++)
    {
        for (int px = 0; px < PREVIEW_WIDTH; px++)
        {
            /* 判断该区域是否包含障碍物 */
            if (PreviewHasObstacle(map, px, py))
            {
                SetColor(obstacleColor);
            }
            else
            {
                SetColor(emptyColor);
            }

            /* 使用带背景颜色的空格绘制 */
            PutText(x + px, y + py, L" ");
        }
    }

    /* 恢复默认颜色 */
    SetColor(7);
}

/*
 * 功能：绘制单张地图卡片
 */
static void RenderMapCard(int index)
{
    /* 检查地图编号 */
    if (index < 0 || index >= MAP_COUNT)
    {
        return;
    }

    /* 计算卡片所在行列 */
    int row = index / 3;
    int col = index % 3;

    /* 获取卡片左上角坐标 */
    int x = g_cardX[col];
    int y = g_cardY[row];

    /* 判断当前地图是否选中 */
    int selected = (index == g_selectedMap);

    /* 设置卡片颜色 */
    WORD color = selected ? 10 : 7;

    /* 创建地图结构体 */
    GameMap map;

    /* 初始化真实地图数据 */
    InitMap(&map, (MapMode)index);

    /* 保存地图标题 */
    wchar_t title[64];

    SetColor(color);

    /* ================= 顶部边框 ================= */

    PutText(x, y, L"+--------------+");

    /* ================= 地图名称 ================= */

    swprintf(
        title,
        64,
        L"%02d %ls",
        index + 1,
        GetMapName((MapMode)index)
    );

    /* 绘制标题所在行 */
    PutText(x, y + 1, L"|              |");

    /* 绘制地图标题 */
    PutText(x + 2, y + 1, title);

    /* ================= 地图预览 ================= */

    /* 绘制缩略图左右边框 */
    for (int i = 0; i < PREVIEW_HEIGHT; i++)
    {
        PutText(x, y + 2 + i, L"|");

        PutText(x + CARD_WIDTH - 1,
                y + 2 + i,
                L"|");
    }

    /* 绘制真实地图缩略图 */
    RenderMapPreview(
        x + 1,
        y + 2,
        &map,
        selected
    );

    /* 恢复卡片颜色 */
    SetColor(color);

    /* ================= 地图规则 ================= */

    PutText(x, y + 7, L"|              |");

    if (map.canWrap)
    {
        PutText(x + 4, y + 7, L"允许穿墙");
    }
    else
    {
        PutText(x + 4, y + 7, L"边界致命");
    }

    /* ================= 底部边框 ================= */

    PutText(x, y + 8, L"+--------------+");

    /* 恢复默认颜色 */
>>>>>>> main
    SetColor(7);
}

// 绘制六张地图
static void RenderAllMaps(void)
{
    for (int i = 0; i < MAP_COUNT; i++)
    {
        RenderMapCard(i);
    }
}

<<<<<<< HEAD
/* ================= 速度选择绘制 ================= */

// 绘制五档速度选择条
=======
/*
 * 功能：绘制五档分段式速度条
 *
 * 亮绿色：已达到的速度档位
 * 灰色：未达到的速度档位
 */
>>>>>>> main
static void RenderSpeed(void)
{
    wchar_t line[64];

<<<<<<< HEAD
    PutText(2, 22, L"初始速度选择：");

    for (int i = 0; i < 5; i++)
    {
        int x = 4 + i * 9;

        if (g_selectedLevel == i + 1)
        {
            SetColor(10);

            swprintf(
                line,
                64,
                L"[ %d档 ]",
                i + 1
            );
        }
        else
        {
            SetColor(7);

            swprintf(
                line,
                64,
                L"  %d档  ",
                i + 1
            );
        }

        PutText(x, 23, line);
    }

    SetColor(7);

=======
    /* 色块字符串 */
    wchar_t block[SPEED_BLOCK_WIDTH + 1];

    /* 使用空格填充色块 */
    for (int i = 0; i < SPEED_BLOCK_WIDTH; i++)
    {
        block[i] = L' ';
    }

    block[SPEED_BLOCK_WIDTH] = L'\0';

    /* ================= 速度标题 ================= */

    SetColor(15);

    swprintf(
        line,
        64,
        L"初始速度   %d 档",
        g_selectedLevel
    );

    PutText(SPEED_X, SPEED_Y - 1, line);

    /* ================= 绘制五个色块 ================= */

    for (int i = 0; i < SPEED_COUNT; i++)
    {
        /* 当前色块对应的档位 */
        int level = LEVEL_MIN + i;

        /* 计算色块横坐标 */
        int x = SPEED_X +
                i * (SPEED_BLOCK_WIDTH + SPEED_GAP);

        /* 判断当前色块是否亮起 */
        if (level <= g_selectedLevel)
        {
            /* 已选档位：亮绿色 */
            SetColor(SPEED_ACTIVE);
        }
        else
        {
            /* 未选档位：灰色 */
            SetColor(SPEED_INACTIVE);
        }

        /* 绘制矩形色块 */
        for (int j = 0; j < SPEED_BLOCK_HEIGHT; j++)
        {
            PutText(x, SPEED_Y + j, block);
        }
    }

    /* 恢复默认颜色 */
    SetColor(7);

    /* ================= 显示移动间隔 ================= */

    int speed = SpeedFor(g_selectedLevel, 0);

>>>>>>> main
    swprintf(
        line,
        64,
        L"当前间隔：%d ms",
<<<<<<< HEAD
        g_speedValues[g_selectedLevel - 1]
    );

    PutText(2, 25, line);
}

/* ================= 开始按钮 ================= */

// 绘制开始游戏按钮
static void RenderStartButton(void)
{
    SetColor(10);

    PutText(65, 23, L"+------------------+");
    PutText(65, 24, L"|   开始游戏 ENTER   |");
    PutText(65, 25, L"+------------------+");

=======
        speed
    );

    PutText(SPEED_X, SPEED_Y + 2, line);

    /* 恢复默认颜色 */
    SetColor(7);
}
/*
 * 功能：绘制开始游戏按钮
 */
static void RenderStartButton(void)
{
    /* 绘制按钮边框 */
    DrawBox(
        START_X,
        START_Y,
        START_WIDTH,
        START_HEIGHT,
        10
    );

    /* 按钮文字颜色 */
    SetColor(10);

    /* 单独绘制按钮文字 */
    PutText(
        START_X + 3,
        START_Y + 1,
        L"开始游戏 ENTER"
    );

    /* 恢复默认颜色 */
    SetColor(7);
}

/* ================= 玩家信息绘制 ================= */

/*
 * 功能：显示当前玩家名称
 */
static void RenderPlayerInfo(const wchar_t *playerName)
{
    wchar_t name[NAME_LEN];

    wchar_t line[64];

    /* 判断玩家名称是否合法 */
    if (playerName == NULL ||
        playerName[0] == L'\0')
    {
        playerName = L"未命名";
    }

    /* 限制玩家名称显示宽度 */
    FormatRankName(
        name,
        NAME_LEN,
        playerName,
        18
    );

    /* 格式化玩家信息 */
    swprintf(
        line,
        64,
        L"当前玩家：%ls",
        name
    );

    /* 使用亮绿色显示玩家名称 */
    SetColor(10);

    /* 输出玩家信息 */
    PutText(19, 1, line);

    /* 恢复默认颜色 */
    SetColor(7);
}

/* ================= 音效状态显示 ================= */

/*
 * 功能：显示当前音效开启或关闭状态
 */
static void RenderSoundStatus(void)
{
    /* 判断当前音效状态 */
    if (SoundIsEnabled())
    {
        /* 开启状态：亮绿色 */
        SetColor(10);

        PutText(61, 0, L"F5 音效：开启");
    }
    else
    {
        /* 关闭状态：灰色 */
        SetColor(8);

        PutText(61, 0, L"F5 音效：关闭");
    }

    /* 恢复默认颜色 */
>>>>>>> main
    SetColor(7);
}

/* ================= 整体界面绘制 ================= */

// 绘制设置界面
<<<<<<< HEAD
static void SettingRender(void)
{
    ClearScreen();

    if (!UpdateView())
        return;
=======
static void SettingRender(const wchar_t *playerName)
{
    ClearScreen();

    /* 更新窗口可见区域 */
    if (!UpdateView())
    {
        return;
    }

    /* 获取窗口尺寸 */
    int width = g_view.Right - g_view.Left + 1;

    int height = g_view.Bottom - g_view.Top + 1;

    /* 检查窗口是否过小 */
    if (width < SETTING_WIDTH ||
        height < SETTING_HEIGHT)
    {
        SetColor(14);

        PutText(2, 0, L"当前窗口尺寸过小");

        PutText(2, 2, L"请按 F4 自动调整窗口");

        PutText(2, 4, L"按 ESC 返回主菜单");

        SetColor(7);

        return;
    }
>>>>>>> main

    SetColor(11);

    PutText(2, 0, L"==================== 贪 吃 蛇 ====================");

    SetColor(7);

<<<<<<< HEAD
    PutText(2, 1, L"游戏设置");
    PutText(55, 1, L"请选择地图和初始速度");

=======
    /* 左侧标题 */
    PutText(2, 1, L"游戏设置");

    /* 显示玩家名称 */
    RenderPlayerInfo(playerName);

    /* 显示音效状态 */
    RenderSoundStatus();

    /* 右侧提示 */
    SetColor(7);

    PutText(55, 1, L"请选择地图和初始速度");

    /* 绘制六张地图 */
>>>>>>> main
    RenderAllMaps();

    RenderSettingRank();

    RenderSpeed();

    RenderStartButton();

    // 当前显示区域共 FRAME_ROWS + 2 行，有效行号从 0 开始
    PutText(2, FRAME_ROWS + 1,
    L"WASD/方向键：选择地图   鼠标：点击选择   ENTER：开始   ESC：返回");

    SetColor(7);
}

/* ================= 输入处理 ================= */

// 键盘切换地图
static void HandleMapKey(InputKey key)
{
    switch (key)
    {
        case INPUT_LEFT:
            g_selectedMap =
                (g_selectedMap + MAP_COUNT - 1) % MAP_COUNT;
            break;

        case INPUT_RIGHT:
            g_selectedMap =
                (g_selectedMap + 1) % MAP_COUNT;
            break;

        case INPUT_UP:
            g_selectedMap =
                (g_selectedMap + MAP_COUNT - 3) % MAP_COUNT;
            break;

        case INPUT_DOWN:
            g_selectedMap =
                (g_selectedMap + 3) % MAP_COUNT;
            break;

        default:
            return;
    }

    LoadSettingRank(g_selectedMap);
}

<<<<<<< HEAD
// 鼠标点击地图卡片
static int HandleMapMouse(const MouseInput *mouse)
{
    if (mouse == NULL ||
        mouse->type != MOUSE_LEFT_CLICK)
        return 0;

    for (int i = 0; i < MAP_COUNT; i++)
    {
        int row = i / 3;
        int col = i % 3;

        int x = g_cardX[col];
        int y = g_cardY[row];

        if (mouse->x >= x &&
            mouse->x <= x + CARD_WIDTH &&
            mouse->y >= y &&
            mouse->y <= y + CARD_HEIGHT)
        {
            if (g_selectedMap != i)
            {
                g_selectedMap = i;
                LoadSettingRank(g_selectedMap);
            }

=======
/*
 * 功能：处理鼠标点击地图卡片
 *
 * 返回1：地图发生变化
 * 返回0：地图没有变化
 */
static int HandleMapMouse(const MouseInput *mouse)
{
    /* 检查鼠标事件 */
    if (mouse == NULL ||
        mouse->type != MOUSE_LEFT_CLICK)
    {
        return 0;
    }

    /* 遍历六张地图 */
    for (int i = 0; i < MAP_COUNT; i++)
    {
        /* 获取地图所在行列 */
        int row = i / 3;
        int col = i % 3;

        /* 获取地图卡片左上角坐标 */
        int x = g_cardX[col];
        int y = g_cardY[row];

        /* 判断鼠标是否位于卡片内部 */
        if (mouse->x >= x &&
            mouse->x < x + CARD_WIDTH &&
            mouse->y >= y &&
            mouse->y < y + CARD_HEIGHT)
        {
            /* 重复点击当前地图 */
            if (g_selectedMap == i)
            {
                return 0;
            }

            /* 更新当前地图编号 */
            g_selectedMap = i;

            /* 加载对应地图排行榜 */
            LoadSettingRank(g_selectedMap);

>>>>>>> main
            return 1;
        }
    }

    return 0;
}

<<<<<<< HEAD
// 鼠标点击速度档位
static int HandleSpeedMouse(const MouseInput *mouse)
{
    if (mouse == NULL ||
        mouse->type != MOUSE_LEFT_CLICK)
        return 0;

    if (mouse->y != 23)
        return 0;

    for (int i = 0; i < 5; i++)
    {
        int x = 4 + i * 9;

        if (mouse->x >= x && mouse->x <= x + 6)
        {
            g_selectedLevel = i + 1;
=======
/*
 * 功能：根据鼠标点击位置选择速度档位
 */
static int HandleSpeedMouse(const MouseInput *mouse)
{
    /* 检查鼠标事件 */
    if (mouse == NULL ||
        mouse->type != MOUSE_LEFT_CLICK)
    {
        return 0;
    }

    /* 判断鼠标是否位于速度条高度范围内 */
    if (mouse->y < SPEED_Y ||
        mouse->y >= SPEED_Y + SPEED_BLOCK_HEIGHT)
    {
        return 0;
    }

    /* 遍历五个速度色块 */
    for (int i = 0; i < SPEED_COUNT; i++)
    {
        /* 当前色块左侧坐标 */
        int x = SPEED_X +
                i * (SPEED_BLOCK_WIDTH + SPEED_GAP);

        /* 判断点击位置是否处于色块内部 */
        if (mouse->x >= x &&
            mouse->x < x + SPEED_BLOCK_WIDTH)
        {
            /* 计算对应速度档位 */
            int level = LEVEL_MIN + i;

            /* 重复点击当前档位无需刷新 */
            if (g_selectedLevel == level)
            {
                return 0;
            }

            /* 更新当前速度档位 */
            g_selectedLevel = level;

>>>>>>> main
            return 1;
        }
    }

    return 0;
}

<<<<<<< HEAD
// 鼠标点击开始游戏按钮
static int HandleStartMouse(const MouseInput *mouse)
{
    if (mouse == NULL ||
        mouse->type != MOUSE_LEFT_CLICK)
        return 0;

    return mouse->x >= 65 &&
           mouse->x < 85 &&
           mouse->y >= 23 &&
           mouse->y <= 25;
}

/* ================= 设置界面主函数 ================= */

// 设置界面入口
SettingResult SettingRun(int *mapIndex, int *level)
=======
/*
 * 功能：判断鼠标是否点击开始游戏按钮
 */
static int HandleStartMouse(const MouseInput *mouse)
{
    /* 检查鼠标事件 */
    if (mouse == NULL ||
        mouse->type != MOUSE_LEFT_CLICK)
    {
        return 0;
    }

    /* 判断鼠标是否位于按钮范围内 */
    return mouse->x >= START_X &&
           mouse->x < START_X + START_WIDTH &&
           mouse->y >= START_Y &&
           mouse->y < START_Y + START_HEIGHT;
}
/* ================= 设置界面主函数 ================= */

// 设置界面入口
SettingResult SettingRun(int *mapIndex, int *level, 
                         const wchar_t *playerName)
>>>>>>> main
{
    if (mapIndex == NULL || level == NULL)
        return SETTING_CANCEL;

    // 默认选择第一张地图和第三档速度
    g_selectedMap = 0;
    g_selectedLevel = DEFAULT_LEVEL;

    LoadSettingRank(g_selectedMap);

    HideCursor();

<<<<<<< HEAD
    SettingRender();
=======
    SettingRender(playerName);
>>>>>>> main

    while (1)
    {
        Sleep(10);

        InputKey key = GetInput();

        MouseInput mouse;

        int needRender = 0;

<<<<<<< HEAD
        // ESC 返回主菜单
        if (key == INPUT_EXIT)
        {
            RestoreConsoleCursor();
            return SETTING_CANCEL;
        }
=======
        /* F5：开启或关闭音效 */
        if (key == INPUT_SOUND)
        {
            /* 切换音效状态 */
            SoundSetEnabled(!SoundIsEnabled());
        
            /* 开启音效时播放确认音 */
            if (SoundIsEnabled())
            {
                SoundPlay(SOUND_CONFIRM);
            }
        
            /* 窗口足够大时局部更新音效状态 */
            if (g_view.Right - g_view.Left + 1 >= SETTING_WIDTH &&
                g_view.Bottom - g_view.Top + 1 >= SETTING_HEIGHT)
            {
                RenderSoundStatus();
            }
        
            continue;
        }

        /* F2：缩小显示 */
        if (key == INPUT_ZOOM_OUT)
        {
            ScaleDisplay(-1);
        
            needRender = 1;
        }

        /* F3：放大显示 */
        else if (key == INPUT_ZOOM_IN)
        {
            ScaleDisplay(1);
        
            needRender = 1;
        }

        /* F4：自动调整显示 */
        else if (key == INPUT_AUTO)
        {
            ScaleDisplay(0);
        
            needRender = 1;
        }

        /* ESC返回主菜单 */
        if (key == INPUT_EXIT)
        {
            RestoreConsoleCursor();
        
            return SETTING_CANCEL;
        }
        
        /* 检查控制台尺寸变化 */
        if (DisplayChanged() || needRender)
        {
            SettingRender(playerName);
        
            continue;
        }
        
        /* 窗口过小时暂停地图及按钮交互 */
        if (g_view.Right - g_view.Left + 1 < SETTING_WIDTH ||
            g_view.Bottom - g_view.Top + 1 < SETTING_HEIGHT)
        {
            continue;
        }
>>>>>>> main

        // Enter 确认开始游戏
        if (key == INPUT_CONFIRM)
        {
            *mapIndex = g_selectedMap;
            *level = g_selectedLevel;

            RestoreConsoleCursor();

            return SETTING_CONFIRM;
        }

<<<<<<< HEAD
        // 键盘切换地图
        int oldMap = g_selectedMap;

        HandleMapKey(key);

        if (oldMap != g_selectedMap)
            needRender = 1;

        // 鼠标输入
        if (GetMouseInput(&mouse))
        {
            if (HandleMapMouse(&mouse))
                needRender = 1;

            if (HandleSpeedMouse(&mouse))
                needRender = 1;

            // 点击开始游戏
            if (HandleStartMouse(&mouse))
            {
                *mapIndex = g_selectedMap;
                *level = g_selectedLevel;

                RestoreConsoleCursor();

=======
       /* ================= 键盘切换地图 ================= */

        /* 保存切换前的地图编号 */
        int oldMap = g_selectedMap;

        /* 处理键盘地图选择 */
        HandleMapKey(key);

        /* 地图发生变化 */
        if (oldMap != g_selectedMap)
        {
            /* 播放切换音效 */
            SoundPlay(SOUND_MENU_MOVE);
        
            /* 更新设置界面 */
            needRender = 1;
        }

        // 鼠标输入
        /* 处理鼠标点击事件 */
        if (GetMouseInput(&mouse))
        {
            /* 将窗口坐标转换为界面逻辑坐标 */
            mouse.x = (SHORT)(mouse.x - g_offsetX);
        
            mouse.y = (SHORT)(mouse.y - g_offsetY);
        
            /* 点击地图卡片 */
            if (HandleMapMouse(&mouse))
            {
                /* 播放地图切换音效 */
                SoundPlay(SOUND_MENU_MOVE);
            
                /* 刷新设置界面 */
                needRender = 1;
            }
        
            /* 点击速度档位，仅刷新速度条 */
            if (HandleSpeedMouse(&mouse))
            {
                /* 播放速度切换音效 */
                SoundPlay(SOUND_MENU_MOVE);

                RenderSpeed();
            }
        
            /* 点击开始游戏按钮 */
            if (HandleStartMouse(&mouse))
            {
                *mapIndex = g_selectedMap;
            
                *level = g_selectedLevel;
            
                RestoreConsoleCursor();
            
>>>>>>> main
                return SETTING_CONFIRM;
            }
        }

        // 窗口缩放后重新绘制
        if (DisplayChanged())
            needRender = 1;

        if (needRender)
<<<<<<< HEAD
            SettingRender();
=======
            SettingRender(playerName);
>>>>>>> main
    }
}
