#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#include "setting.h"
#include "config.h"
#include "console.h"
#include "input.h"
#include "rank.h"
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

static const int g_cardX[3] = { 2, 19, 36 };
static const int g_cardY[2] = { 3, 12 };

// 当前选择状态
static int g_selectedMap = 0;
static int g_selectedLevel = 3;

// 当前排行榜
static RankTable g_settingRank;

// 当前控制台可视区域
static SMALL_RECT g_view;

/* 设置界面水平偏移量 */
static int g_offsetX = 0;

/* 设置界面垂直偏移量 */
static int g_offsetY = 0;

// // 设置界面内存缓冲区
static CHAR_INFO *g_settingBuffer = NULL;

// 缓冲区宽度和高度
static int g_bufferWidth = 0;
static int g_bufferHeight = 0;

// 当前绘制颜色
static WORD g_currentColor = 7;

/* ================= 控制台绘制工具 ================= */

// 功能：根据当前窗口大小创建或调整设置界面缓冲区
static int ResizeSettingBuffer(int width, int height)
{
    CHAR_INFO *newBuffer;

    if (width <= 0 || height <= 0)
    {
        return 0;
    }

    /* 检查内存分配大小，防止整数溢出 */
    if ((size_t)width >
        ((size_t)-1) / (size_t)height / sizeof(CHAR_INFO))
    {
        return 0;
    }

    newBuffer = (CHAR_INFO *)malloc(
        (size_t)width * height * sizeof(CHAR_INFO)
    );

    if (newBuffer == NULL)
    {
        return 0;
    }

    /* 创建成功后再释放旧缓冲区 */
    free(g_settingBuffer);

    g_settingBuffer = newBuffer;
    g_bufferWidth = width;
    g_bufferHeight = height;

    return 1;
}

// 功能：清空内存缓冲区
static void ClearSettingBuffer(void)
{
    if (g_settingBuffer == NULL)
    {
        return;
    }

    for (int i = 0; i < g_bufferWidth * g_bufferHeight; i++)
    {
        g_settingBuffer[i].Char.UnicodeChar = L' ';
        g_settingBuffer[i].Attributes = 7;
    }

    g_currentColor = 7;
}

// 功能：将完整缓冲区一次性输出到控制台
static void FlushSettingBuffer(void)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    COORD bufferSize;
    COORD bufferPosition = {0, 0};

    SMALL_RECT target;

    if (g_settingBuffer == NULL)
    {
        return;
    }

    bufferSize.X = (SHORT)g_bufferWidth;
    bufferSize.Y = (SHORT)g_bufferHeight;

    /* 输出到当前可见窗口 */
    target = g_view;

    WriteConsoleOutputW(
        output,
        g_settingBuffer,
        bufferSize,
        bufferPosition,
        &target
    );
}

// 功能：释放设置界面缓冲区
static void FreeSettingBuffer(void)
{
    free(g_settingBuffer);

    g_settingBuffer = NULL;

    g_bufferWidth = 0;
    g_bufferHeight = 0;
}


// 只更新当前绘制颜色，不直接操作控制台
static void SetColor(WORD color)
{
    g_currentColor = color;
}

// >>> [修改]///
// 功能：将文字写入设置界面内存缓冲区
// 自动应用居中偏移量，并检查缓冲区边界
static void PutText(int x, int y, const wchar_t *str)
{
    int drawX;
    int drawY;
    int column = 0;

    if (str == NULL || g_settingBuffer == NULL)
    {
        return;
    }

    /* 应用居中偏移量 */
    drawX = x + g_offsetX;
    drawY = y + g_offsetY;

    /* 检查纵向边界 */
    if (drawY < 0 || drawY >= g_bufferHeight)
    {
        return;
    }

    /* 检查横向起始位置 */
    if (drawX < 0 || drawX >= g_bufferWidth)
    {
        return;
    }

    for (int i = 0; str[i] != L'\0'; i++)
    {
        /* ASCII字符占1列，中文字符按2列处理 */
        int charWidth = (str[i] <= 127) ? 1 : 2;

        /* 防止文字超出缓冲区 */
        if (drawX + column + charWidth > g_bufferWidth)
        {
            break;
        }

        int index = drawY * g_bufferWidth + drawX + column;

        /* 写入字符 */
        g_settingBuffer[index].Char.UnicodeChar = str[i];

        g_settingBuffer[index].Attributes = g_currentColor;

        /* 中文字符的第二个显示位置填充空格 */
        if (charWidth == 2)
        {
            g_settingBuffer[index + 1].Char.UnicodeChar = L' ';

            g_settingBuffer[index + 1].Attributes = g_currentColor;
        }

        column += charWidth;
    }
}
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
static void RenderSettingRank(void)
{
    wchar_t line[128];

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

    swprintf(
        line,
        128,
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
    SetColor(7);
}

/* ================= 地图卡片绘制 ================= */

/* ================= 缩略图采样 ================= */

/*
 * 半格字符开关
 * 1：用 ▀ ▄ █ 画 12 列 × 6 半格（3 个字符行），内容居中在 14×5 的预览区
 * 0：兼容方案，12 列 × 3 行整格色块，同样居中
 *    机房字体把 ▀ ▄ █ 当全角渲染、预览错位时改回 0
 */
#ifndef PREVIEW_USE_HALF_BLOCK
#define PREVIEW_USE_HALF_BLOCK 1
#endif

/*
 * 缩略图采样网格：12 列 × 6 半格
 * 内容占 12 列 × 3 行，放进 14 列 × 5 行的预览区，
 * 左右各留 1 列、上下各留 1 行 → 正好居中。
 */
#define PREVIEW_COLS      12
#define PREVIEW_HALF_ROWS 6

/* ================= 地图预览缓存 ================= */

/* 单张地图的缩略图数据 */
typedef struct
{
    /* 缩略图障碍物网格：1表示有墙，0表示空地 */
    unsigned char grid[PREVIEW_HALF_ROWS][PREVIEW_COLS];

    /* 是否允许穿墙 */
    int canWrap;

} MapPreviewCache;

/* 六张地图的缩略图缓存 */
static MapPreviewCache g_mapPreviews[MAP_COUNT];

/* 缓存是否已经初始化 */
static int g_previewReady = 0;

/*
 * 纵向采样边界表（共 PREVIEW_HALF_ROWS + 1 个，上下镜像对称）
 *   0~3   上部障碍    （双塔的竖墙上段、回廊的上横墙、交错栈道的上竖墙上段）
 *   4~8   上部障碍    （回廊的竖墙和短桩、交错栈道的横档、四角群岛的上排方块）
 *   9     中间通道    （双塔、折角回廊中间的缺口，这一行没有墙）
 *   10    中间通道
 *   11~15 下部障碍    （回廊的短桩和竖墙、交错栈道的横档和竖墙）
 *   16~19 下部障碍    （双塔的横墙、回廊的下横墙、交错栈道的下竖墙）
 */
static const int g_previewRowEdge[PREVIEW_HALF_ROWS + 1] =
{
    0, 4, 9, 10, 11, 16, 20
};

/*
 * 横向采样边界表（共 PREVIEW_COLS + 1 个，左右镜像对称）
 *
 * 为什么不用平均分：40 列平均分成 12 列是每列 3.33 格，
 * 地图里的墙只有 1 格厚，平均分时细墙和相邻的横档会被分进同一列，
 * 缩略图里就粘成一整块（交错栈道的立柱和横档之间没有空隙）。
 * 这里按各张地图的立柱、横档位置取对称边界：
 *   0~6    左边界空白 + 回廊外侧立柱
 *   7~8    四角群岛左块左半 + 交错栈道左侧立柱
 *   9~11   双塔立柱 + 交错栈道的空档（保证立柱和横档之间留出空格）
 *   12~14  交错栈道左横档
 *   15~16  折角回廊左侧短桩
 *   17~19  交错栈道的立柱
 *   右侧 6 列与左侧镜像
 */
static const int g_previewColEdge[PREVIEW_COLS + 1] =
{
    0, 7, 9, 12, 15, 17, 20, 23, 25, 28, 31, 33, 40
};

/*
 * 功能：判断一个采样块里是否有墙
 *
 * 说明：只要采样块里有一个障碍物就算墙。
 *      地图里的墙只有一格厚，按覆盖率取阈值会把细墙直接丢掉，
 *      缩略图就会缺墙，和地图对不上。
 */
static int PreviewBlockFilled(const GameMap *map,
                              int startX, int endX,
                              int startY, int endY)
{
    for (int y = startY; y < endY; y++)
    {
        for (int x = startX; x < endX; x++)
        {
            if (IsObstacle(map, x, y))
            {
                return 1;
            }
        }
    }

    return 0;
}

/*
 * 功能：初始化所有地图的缩略图缓存
 * 说明：整个程序运行期间只需要生成一次
 */
static void InitMapPreviewCache(void)
{
    /* 已经生成缓存，直接返回 */
    if (g_previewReady)
    {
        return;
    }

    GameMap map;

    /* 遍历全部地图 */
    for (int i = 0; i < MAP_COUNT; i++)
    {
        /* 初始化真实地图 */
        InitMap(&map, (MapMode)i);

        /* 获取当前地图对应的缓存 */
        MapPreviewCache *preview = &g_mapPreviews[i];

        /* 保存穿墙规则 */
        preview->canWrap = map.canWrap;

        /* 遍历缩略图的每一行 */
        for (int h = 0; h < PREVIEW_HALF_ROWS; h++)
        {
            int y0 = g_previewRowEdge[h];
            int y1 = g_previewRowEdge[h + 1];

            /* 遍历缩略图的每一列 */
            for (int c = 0; c < PREVIEW_COLS; c++)
            {
                int x0 = g_previewColEdge[c];
                int x1 = g_previewColEdge[c + 1];

                /* 计算当前区域是否存在障碍物 */
                preview->grid[h][c] =
                    (unsigned char)PreviewBlockFilled(
                        &map,
                        x0, x1,
                        y0, y1
                    );
            }
        }
    }

    /* 所有地图缓存生成完成 */
    g_previewReady = 1;
}

/*
 * 功能：根据缓存绘制地图缩略图
 *
 * x、y：缩略图区域左上角坐标
 * preview：当前地图的缩略图缓存
 * selected：当前地图是否被选中
 */
static void RenderMapPreview(
    int x,
    int y,
    const MapPreviewCache *preview,
    int selected)
{
    if (preview == NULL)
    {
        return;
    }

    /* 空地颜色 */
    const WORD emptyColor = 0;

    /* 缩略图实际占用的字符行数 */
    const int rows = (PREVIEW_HALF_ROWS + 1) / 2;

    /* 计算居中偏移 */
    const int offsetX =
        (PREVIEW_WIDTH - PREVIEW_COLS) / 2;

    const int offsetY =
        (PREVIEW_HEIGHT - rows) / 2;

    /* 清空预览区域，避免残留 */
    for (int r = 0; r < PREVIEW_HEIGHT; r++)
    {
        for (int c = 0; c < PREVIEW_WIDTH; c++)
        {
            SetColor(emptyColor);

            PutText(x + c, y + r, L" ");
        }
    }

#if PREVIEW_USE_HALF_BLOCK

    /* 选中亮绿，未选中亮灰 */
    WORD wallColor = selected
        ? (FOREGROUND_GREEN |
           FOREGROUND_INTENSITY)
        : (FOREGROUND_RED |
           FOREGROUND_GREEN |
           FOREGROUND_BLUE |
           FOREGROUND_INTENSITY);

    /* 每两个半格合并成一个字符 */
    for (int r = 0; r < rows; r++)
    {
        int topRow = r * 2;
        int botRow = r * 2 + 1;

        for (int c = 0; c < PREVIEW_COLS; c++)
        {
            /* 直接读取缓存 */
            int top = preview->grid[topRow][c];

            int bot = (botRow < PREVIEW_HALF_ROWS)
                ? preview->grid[botRow][c]
                : 0;

            const wchar_t *ch;

            if (top && bot)
            {
                ch = L"█";
            }
            else if (top)
            {
                ch = L"▀";
            }
            else if (bot)
            {
                ch = L"▄";
            }
            else
            {
                ch = L" ";
            }

            /* 根据选中状态设置颜色 */
            SetColor((top || bot)
                     ? wallColor
                     : emptyColor);

            PutText(
                x + offsetX + c,
                y + offsetY + r,
                ch
            );
        }
    }

#else

    /* 兼容模式：使用背景色块绘制 */
    WORD wallBg = selected
        ? (BACKGROUND_GREEN |
           BACKGROUND_INTENSITY)
        : (BACKGROUND_RED |
           BACKGROUND_GREEN |
           BACKGROUND_BLUE |
           BACKGROUND_INTENSITY);

    for (int r = 0; r < rows; r++)
    {
        int topRow = r * 2;
        int botRow = r * 2 + 1;

        for (int c = 0; c < PREVIEW_COLS; c++)
        {
            /* 直接读取缓存 */
            int top = preview->grid[topRow][c];

            int bot = (botRow < PREVIEW_HALF_ROWS)
                ? preview->grid[botRow][c]
                : 0;

            SetColor((top || bot)
                     ? wallBg
                     : emptyColor);

            PutText(
                x + offsetX + c,
                y + offsetY + r,
                L" "
            );
        }
    }

#endif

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

    /* 获取当前地图的缩略图缓存 */
    const MapPreviewCache *preview =
        &g_mapPreviews[index];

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

    /* 使用缓存绘制地图缩略图 */
    RenderMapPreview(
        x + 1,
        y + 2,
        preview,
        selected
    );

    /* 恢复卡片颜色 */
    SetColor(color);

    /* ================= 地图规则 ================= */

    PutText(x, y + 7, L"|              |");

    if (preview->canWrap)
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

/*
 * 功能：绘制五档分段式速度条
 *
 * 亮绿色：已达到的速度档位
 * 灰色：未达到的速度档位
 */
static void RenderSpeed(void)
{
    wchar_t line[64];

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

    swprintf(
        line,
        64,
        L"当前间隔：%d ms",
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
    SetColor(7);
}

/* ================= 整体界面绘制 ================= */

// 功能：在内存缓冲区中绘制完整设置界面
static void SettingRender(const wchar_t *playerName)
{
    int width;
    int height;

    /* 更新窗口可见区域 */
    if (!UpdateView())
    {
        return;
    }

    /* 获取窗口尺寸 */
    width = g_view.Right - g_view.Left + 1;
    height = g_view.Bottom - g_view.Top + 1;

    /* 根据窗口尺寸创建缓冲区 */
    if (!ResizeSettingBuffer(width, height))
    {
        return;
    }

    /* 清空内存缓冲区，而不是清空控制台 */
    ClearSettingBuffer();

    /* 检查窗口是否过小 */
    if (width < SETTING_WIDTH ||
        height < SETTING_HEIGHT)
    {
        SetColor(14);

        PutText(2, 0, L"当前窗口尺寸过小");

        PutText(2, 2, L"请按 F4 自动调整窗口");

        PutText(2, 4, L"按 ESC 返回主菜单");

        SetColor(7);

        FlushSettingBuffer();

        return;
    }

    /* 绘制标题 */
    SetColor(11);

    PutText(2, 0, L"==================== 贪 吃 蛇 ====================");

    SetColor(7);

    /* 绘制游戏设置标题 */
    PutText(2, 1, L"游戏设置");

    /* 绘制玩家名称 */
    RenderPlayerInfo(playerName);

    /* 绘制音效状态 */
    RenderSoundStatus();

    /* 绘制右侧提示 */
    SetColor(7);

    PutText(55, 1, L"请选择地图和初始速度");

    /* 绘制六张地图 */
    RenderAllMaps();

    /* 绘制排行榜 */
    RenderSettingRank();

    /* 绘制速度选择条 */
    RenderSpeed();

    /* 绘制开始游戏按钮 */
    RenderStartButton();

    /* 绘制操作提示 */
    PutText(
        2,
        FRAME_ROWS + 1,
        L"WASD/方向键：选择地图   鼠标：点击选择   ENTER：开始   ESC：返回"
    );

    SetColor(7);

    /* 完成所有绘制后统一输出 */
    FlushSettingBuffer();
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

            return 1;
        }
    }

    return 0;
}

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

            return 1;
        }
    }

    return 0;
}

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
{
    if (mapIndex == NULL || level == NULL)
        return SETTING_CANCEL;

    /* 初始化地图预览缓存 */
    InitMapPreviewCache();

    // 默认选择第一张地图和第三档速度
    g_selectedMap = 0;
    g_selectedLevel = DEFAULT_LEVEL;

    LoadSettingRank(g_selectedMap);

    HideCursor();

    SettingRender(playerName);

    while (1)
    {
        Sleep(10);

        InputKey key = GetInput();

        MouseInput mouse;

        int needRender = 0;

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
                // 将更新后的音效状态同步输出
                FlushSettingBuffer();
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
            FreeSettingBuffer();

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

                /* 数字键 1~5 选择初始速度档位（窗口尺寸检查通过后才处理） */
        if (key >= INPUT_LEVEL_1 && key <= INPUT_LEVEL_5)
        {
            int level = key - INPUT_LEVEL_1 + 1;

            /* 档位没有变化时不重复播放音效、不重画 */
            if (level != g_selectedLevel)
            {
                g_selectedLevel = level;

                SoundPlay(SOUND_MENU_MOVE);

                RenderSpeed();

                /* 把更新后的速度条输出到控制台 */
                FlushSettingBuffer();
            }

            continue;
        }


        // Enter 确认开始游戏
        if (key == INPUT_CONFIRM)
        {
            *mapIndex = g_selectedMap;
            *level = g_selectedLevel;

            FreeSettingBuffer();

            RestoreConsoleCursor();

            return SETTING_CONFIRM;
        }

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
                FlushSettingBuffer();
            }
        
            /* 点击开始游戏按钮 */
            if (HandleStartMouse(&mouse))
            {
                *mapIndex = g_selectedMap;
            
                *level = g_selectedLevel;
            
                FreeSettingBuffer();
                
                RestoreConsoleCursor();
            
                return SETTING_CONFIRM;
            }
        }

        // 窗口缩放后重新绘制
        if (DisplayChanged())
            needRender = 1;

        if (needRender)
            SettingRender(playerName);
    }
}
