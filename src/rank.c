#include "rank.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include "console.h"
#include <errno.h>
#include <io.h>

// 六张地图各自的排行榜存档文件
// 前两个文件名保持不变，兼容旧版排行榜数据
static const wchar_t *g_rankFiles[RANK_MAP_COUNT] =
{
    L"rank_classic.dat",     // 0：方寸围城
    L"rank_wrap.dat",        // 1：环游原野
    L"rank_island.dat",      // 2：四角群岛
    L"rank_tower.dat",       // 3：双塔长廊
    L"rank_corridor.dat",    // 4：折角回廊
    L"rank_crossroad.dat"    // 5：交错栈道
};

// 六张地图对应的排行榜显示名称
static const wchar_t *g_rankNames[RANK_MAP_COUNT] =
{
    L"方寸围城",
    L"环游原野",
    L"四角群岛",
    L"双塔长廊",
    L"折角回廊",
    L"交错栈道"
};

// 根据地图类型返回存档文件名
const wchar_t *RankFileForMap(int mapType)
{
    // 下标越界直接返回空指针，调用方需自行判空
    if (mapType < 0 || mapType >= RANK_MAP_COUNT)
        return NULL;
    return g_rankFiles[mapType];
}

// 根据地图类型返回地图显示名称
const wchar_t *RankMapName(int mapType)
{
    if (mapType < 0 || mapType >= RANK_MAP_COUNT)
        return NULL;
    return g_rankNames[mapType];
}

/* 初始化排行榜 */
void RankInit(RankTable *rt)
{
    if (rt == NULL)
        return;

    /* 清空整个排行榜结构体 */
    memset(rt, 0, sizeof(*rt));
}

//冒泡排序
static void RankSort(RankTable *rt)
{
    for (int i = 0;i < rt->valid_num - 1;i++)
    {
        for (int j = 0; j < rt->valid_num - i - 1;j++)
        {
            if (rt->data[j].score < rt->data[j+1].score)
            {
                RankItem temp = rt->data[j];
                rt->data[j] = rt->data[j+1];
                rt->data[j+1] = temp;
            }
        }
    }
}

// 添加一条成绩：未满直接追加；已满只有超过最后一名才替换；最后统一重排
void RankAdd(RankTable *rt, const wchar_t *playername, int score)
{
    // 防御空指针，避免崩溃
    if (rt == NULL || playername == NULL)
        return;

    // 榜单还没存满：追加到末尾
    if (rt->valid_num < RANK_MAX)
    {
        // 【修改】用宽字符拷贝，strncpy -> wcsncpy
        wcsncpy(rt->data[rt->valid_num].name, playername, NAME_LEN - 1);
        rt->data[rt->valid_num].name[NAME_LEN - 1] = L'\0';   // 保证结尾
        rt->data[rt->valid_num].score = score;
        rt->valid_num++;
    }
    else
    {
        // 榜单已满：只有分数超过最后一名才替换
        if (score > rt->data[RANK_MAX - 1].score)
        {
            wcsncpy(rt->data[RANK_MAX - 1].name, playername, NAME_LEN - 1);
            rt->data[RANK_MAX - 1].name[NAME_LEN - 1] = L'\0';
            rt->data[RANK_MAX - 1].score = score;
        }
    }

    // 添加完成后重新排序
    RankSort(rt);
}

/* 检查排行榜数据是否合法 */
static int IsRankValid(const RankTable *rt)
{
    if (rt == NULL)
        return 0;

    /* 检查有效记录数量 */
    if (rt->valid_num < 0 ||
        rt->valid_num > RANK_MAX)
    {
        return 0;
    }

    for (int i = 0; i < rt->valid_num; i++)
    {
        /* 分数不能为负数 */
        if (rt->data[i].score < 0)
            return 0;

        /* 玩家名称不能为空 */
        if (rt->data[i].name[0] == L'\0')
            return 0;

        /* 名称必须存在结束符 */
        if (wmemchr(rt->data[i].name,
                    L'\0',
                    NAME_LEN) == NULL)
        {
            return 0;
        }

        /* 排行榜必须按照分数降序排列 */
        if (i > 0 &&
            rt->data[i - 1].score < rt->data[i].score)
        {
            return 0;
        }
    }

    return 1;
}

/* 从文件加载排行榜 */
RankLoadResult RankLoad(RankTable *rt,
                        const wchar_t *filename)
{
    if (rt == NULL)
        return RANK_LOAD_ERROR;

    /* 默认初始化为空榜 */
    RankInit(rt);

    if (filename == NULL)
        return RANK_LOAD_ERROR;

    /* 打开排行榜文件 */
    FILE *fp = _wfopen(filename, L"rb");

    if (fp == NULL)
    {
        /* 首次运行，文件尚未创建 */
        if (errno == ENOENT)
            return RANK_LOAD_NOT_FOUND;

        /* 其他文件打开错误 */
        return RANK_LOAD_ERROR;
    }

    /* 使用临时结构体读取数据 */
    RankTable temp = {0};

    /* 读取有效记录数量和完整排行榜 */
    int readOK =
        fread(&temp.valid_num, sizeof(int), 1, fp) == 1 &&
        fread(temp.data, sizeof(RankItem),
              RANK_MAX, fp) == RANK_MAX;

    /* 检查文件是否存在多余数据 */
    int extra = readOK ? fgetc(fp) : EOF;

    /* 检查读取过程中是否出现错误 */
    int readError = ferror(fp);

    if (fclose(fp) != 0 || readError)
        return RANK_LOAD_ERROR;

    /* 检查文件完整性 */
    if (!readOK || extra != EOF)
        return RANK_LOAD_CORRUPT;

    /* 检查排行榜内容是否合法 */
    if (!IsRankValid(&temp))
        return RANK_LOAD_CORRUPT;

    /* 全部检查通过后更新排行榜 */
    *rt = temp;

    return RANK_LOAD_OK;
}

/* 安全保存排行榜 */
int RankSave(const RankTable *rt,
             const wchar_t *filename)
{
    if (rt == NULL || filename == NULL)
        return 0;

    /* 保存前再次检查数据 */
    if (!IsRankValid(rt))
        return 0;

    wchar_t tempFile[MAX_PATH];

    /* 在当前目录创建唯一的临时文件 */
    if (GetTempFileNameW(L".", L"SNK",
                         0, tempFile) == 0)
    {
        return 0;
    }

    FILE *fp = _wfopen(tempFile, L"wb");

    if (fp == NULL)
    {
        DeleteFileW(tempFile);
        return 0;
    }

    int success = 1;

    /* 写入有效记录数量 */
    if (fwrite(&rt->valid_num,
               sizeof(int), 1, fp) != 1)
    {
        success = 0;
    }

    /* 写入全部排行榜记录 */
    if (success &&
        fwrite(rt->data, sizeof(RankItem),
               RANK_MAX, fp) != RANK_MAX)
    {
        success = 0;
    }

    /* 刷新C语言文件缓冲区 */
    if (success && fflush(fp) != 0)
    {
        success = 0;
    }

    /* 将数据提交到磁盘 */
    if (success && _commit(_fileno(fp)) != 0)
    {
        success = 0;
    }

    /* 无论是否成功，都必须关闭文件 */
    if (fclose(fp) != 0)
    {
        success = 0;
    }

    /* 写入失败，删除临时文件 */
    if (!success)
    {
        DeleteFileW(tempFile);
        return 0;
    }

    /* 使用临时文件替换原排行榜 */
    if (!MoveFileExW(tempFile,
                     filename,
                     MOVEFILE_REPLACE_EXISTING |
                     MOVEFILE_WRITE_THROUGH))
    {
        DeleteFileW(tempFile);
        return 0;
    }

    return 1;
}

/* ================= 排行榜界面配置 ================= */

/* 排行榜外框尺寸（列 × 行） */
#define RANK_BOX_W      46
#define RANK_BOX_H      21

/* 内容区宽度（去掉左右边框） */
#define RANK_INNER_W    (RANK_BOX_W - 2)

/* 各列相对边框左边的起始列，保证排名、名字、分数固定列对齐 */
#define RANK_COL_RANK   3
#define RANK_COL_NAME   10
#define RANK_COL_SCORE  38
#define RANK_NAME_W     20
#define RANK_SCORE_W    6

/* 界面配色（Windows 控制台前景色属性） */
#define RANK_C_TITLE    (FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)                     /* 亮青色 */
#define RANK_C_MAP      (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)                     /* 黄色 */
#define RANK_C_BORDER   (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)                          /* 灰白色 */
#define RANK_C_TEXT     (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)                          /* 灰白色 */
#define RANK_C_HINT     (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)                     /* 黄色 */
#define RANK_C_FIRST    (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)                     /* 第一名：金黄色 */
#define RANK_C_SECOND   (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)   /* 第二名：亮白色 */
#define RANK_C_THIRD    (FOREGROUND_RED | FOREGROUND_GREEN)                                            /* 第三名：暗黄色 */
#define RANK_C_NORMAL   (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)                          /* 其他成绩：灰白色 */
#define RANK_C_EMPTY    (FOREGROUND_INTENSITY)                                                         /* 空白排名：深灰色 */

/* 离屏缓冲区：整屏画完一次性输出，切换地图不会闪屏 */
static CHAR_INFO *g_rankBuffer = NULL;
static int g_rankBufW = 0;
static int g_rankBufH = 0;

/*
 * 字符在控制台里占用的列数
 * ASCII、箭头等占 1 列；汉字和全角符号占 2 列
 */
static int RankCharWidth(wchar_t ch)
{
    if (ch >= 0x4e00)      /* CJK 统一汉字 */
        return 2;
    if (ch >= 0xff00)      /* 全角符号，例如 ： */
        return 2;
    return 1;
}

/* 计算字符串占用的显示列数 */
static int RankTextCols(const wchar_t *s)
{
    int cols = 0;
    if (s == NULL)
        return 0;
    for (int i = 0; s[i] != L'\0'; i++)
        cols += RankCharWidth(s[i]);
    return cols;
}

/* 按窗口大小创建或调整离屏缓冲区 */
static int RankResizeBuffer(int width, int height)
{
    CHAR_INFO *newBuffer;

    if (width <= 0 || height <= 0)
        return 0;

    /* 防止整数溢出 */
    if ((size_t)width > ((size_t)-1) / (size_t)height / sizeof(CHAR_INFO))
        return 0;

    newBuffer = (CHAR_INFO *)malloc((size_t)width * height * sizeof(CHAR_INFO));
    if (newBuffer == NULL)
        return 0;

    free(g_rankBuffer);
    g_rankBuffer = newBuffer;
    g_rankBufW = width;
    g_rankBufH = height;
    return 1;
}

/* 把整个缓冲区清成黑底空格 */
static void RankClearBuffer(void)
{
    for (int i = 0; i < g_rankBufW * g_rankBufH; i++)
    {
        g_rankBuffer[i].Char.UnicodeChar = L' ';
        g_rankBuffer[i].Attributes = RANK_C_TEXT;
    }
}

/* 往缓冲区写一个字符，汉字占两列时把后一格补成空格 */
static void RankPutChar(int x, int y, wchar_t ch, WORD color)
{
    if (g_rankBuffer == NULL)
        return;
    if (x < 0 || x >= g_rankBufW || y < 0 || y >= g_rankBufH)
        return;

    g_rankBuffer[y * g_rankBufW + x].Char.UnicodeChar = ch;
    g_rankBuffer[y * g_rankBufW + x].Attributes = color;

    if (RankCharWidth(ch) == 2 && x + 1 < g_rankBufW)
    {
        g_rankBuffer[y * g_rankBufW + x + 1].Char.UnicodeChar = L' ';
        g_rankBuffer[y * g_rankBufW + x + 1].Attributes = color;
    }
}

/* 往缓冲区写一段文字，自动处理汉字宽度 */
static void RankPutText(int x, int y, const wchar_t *s, WORD color)
{
    int cx = x;

    if (s == NULL)
        return;

    for (int i = 0; s[i] != L'\0'; i++)
    {
        int w = RankCharWidth(s[i]);
        if (cx + w > g_rankBufW)
            break;
        RankPutChar(cx, y, s[i], color);
        cx += w;
    }
}

/* 在边框内部水平居中输出一行文字 */
static void RankPutCentered(int boxX, int y, const wchar_t *s, WORD color)
{
    int cols = RankTextCols(s);
    int start = boxX + 1 + (RANK_INNER_W > cols ? (RANK_INNER_W - cols) / 2 : 0);
    RankPutText(start, y, s, color);
}

/* 画一条横向边框（+---...+） */
static void RankDrawDivider(int boxX, int y, WORD color)
{
    wchar_t line[RANK_BOX_W + 1];

    line[0] = L'+';
    for (int i = 1; i < RANK_BOX_W - 1; i++)
        line[i] = L'-';
    line[RANK_BOX_W - 1] = L'+';
    line[RANK_BOX_W] = L'\0';

    RankPutText(boxX, y, line, color);
}

/*
 * 把玩家名字整理成固定显示宽度
 * 超出名字列宽度的中文会被截断，右侧补空格，
 * 保证分数永远从固定列开始，不会被长名字或中文挤歪
 */
static void RankFormatName(wchar_t *dst, int cap, const wchar_t *src)
{
    int used = 0;
    int n = 0;

    if (dst == NULL || cap <= 0)
        return;

    dst[0] = L'\0';
    if (src == NULL)
        src = L"";

    for (int i = 0; src[i] != L'\0' && n < cap - 1; i++)
    {
        int w = RankCharWidth(src[i]);
        if (used + w > RANK_NAME_W)   /* 再放一个字符就压到分数列，直接截断 */
            break;
        dst[n++] = src[i];
        used += w;
    }

    while (used < RANK_NAME_W && n < cap - 1)
    {
        dst[n++] = L' ';
        used++;
    }
    dst[n] = L'\0';
}

/* 名次对应的前景色 */
static WORD RankColorForIndex(int index)
{
    if (index == 0)
        return RANK_C_FIRST;
    if (index == 1)
        return RANK_C_SECOND;
    if (index == 2)
        return RANK_C_THIRD;
    return RANK_C_NORMAL;
}

/*
 * 在控制台居中渲染排行榜
 * mapType 只用于显示地图名称，不参与数据读取
 */
void RankRender(const RankTable *rt, int mapType)
{
    HANDLE out;                          // 标准输出句柄
    CONSOLE_SCREEN_BUFFER_INFO info;     // 控制台缓冲区信息
    SMALL_RECT target;                   // 输出目标区域
    COORD bufSize;                       // 缓冲区大小
    COORD bufPos = {0, 0};               // 缓冲区起点
    int viewW;                           // 窗口可视宽度
    int viewH;                           // 窗口可视高度
    int boxX;                            // 边框左上角列
    int boxY;                            // 边框左上角行
    const wchar_t *mapName;              // 当前地图名称
    wchar_t line[128];                   // 单行文本缓冲
    wchar_t nameCell[64];                // 定宽的名字单元格
    int valid;                           // 有效记录条数
    int i;

    if (rt == NULL)
        return;

    out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!GetConsoleScreenBufferInfo(out, &info))
        return;

    target = info.srWindow;
    viewW = target.Right - target.Left + 1;
    viewH = target.Bottom - target.Top + 1;
    if (viewW <= 0 || viewH <= 0)
        return;

    /* 整个窗口先清成黑底，再在离屏缓冲区里画，一次输出不闪屏 */
    if (!RankResizeBuffer(viewW, viewH))
        return;
    RankClearBuffer();

    /* 整个排行榜在窗口里水平、垂直居中 */
    boxX = (viewW - RANK_BOX_W) / 2;
    boxY = (viewH - RANK_BOX_H) / 2;
    if (boxX < 0)
        boxX = 0;
    if (boxY < 0)
        boxY = 0;

    /* 地图名兜底，避免标题出现空 */
    mapName = RankMapName(mapType);
    if (mapName == NULL)
        mapName = L"未知地图";

    /* 先画左右竖边框，后面画分隔线时交点会覆盖成 '+' */
    for (i = 1; i < RANK_BOX_H - 1; i++)
    {
        RankPutChar(boxX, boxY + i, L'|', RANK_C_BORDER);
        RankPutChar(boxX + RANK_BOX_W - 1, boxY + i, L'|', RANK_C_BORDER);
    }

    /* 第 0 行：上边框 */
    RankDrawDivider(boxX, boxY, RANK_C_BORDER);

    /* 第 1 行：标题（亮青色） */
    RankPutCentered(boxX, boxY + 1, L"排 行 榜  TOP 10", RANK_C_TITLE);

    /* 第 2 行：分隔线 */
    RankDrawDivider(boxX, boxY + 2, RANK_C_BORDER);

    /* 第 3 行：当前地图名称（黄色） */
    swprintf(line, 128, L"当前地图：%ls", mapName);
    RankPutCentered(boxX, boxY + 3, line, RANK_C_MAP);

    /* 第 4 行：分隔线 */
    RankDrawDivider(boxX, boxY + 4, RANK_C_BORDER);

    /* 第 5 行：表头（排名 / 玩家名称 / 分数固定列） */
    RankPutText(boxX + RANK_COL_RANK, boxY + 5, L"排名", RANK_C_TEXT);
    RankPutText(boxX + RANK_COL_NAME, boxY + 5, L"玩家名称", RANK_C_TEXT);
    RankPutText(boxX + RANK_COL_SCORE + 2, boxY + 5, L"分数", RANK_C_TEXT);

    /* 第 6 行：分隔线 */
    RankDrawDivider(boxX, boxY + 6, RANK_C_BORDER);

    /* 有效条数做一次兜底限制，防止异常数据越界 */
    valid = rt->valid_num;
    if (valid < 0)
        valid = 0;
    if (valid > RANK_MAX)
        valid = RANK_MAX;

    /* 第 7~16 行：固定 10 条记录，空白名次用深灰色占位 */
    for (i = 0; i < RANK_MAX; i++)
    {
        int y = boxY + 7 + i;

        if (i < valid)
        {
            WORD color = RankColorForIndex(i);

            /* 名次（固定列） */
            swprintf(line, 128, L"%2d", i + 1);
            RankPutText(boxX + RANK_COL_RANK + 1, y, line, color);

            /* 玩家名称（截断到固定列宽，中文不会压到分数列） */
            RankFormatName(nameCell, 64, rt->data[i].name);
            RankPutText(boxX + RANK_COL_NAME, y, nameCell, color);

            /* 分数（固定列右对齐） */
            swprintf(line, 128, L"%6d", rt->data[i].score);
            RankPutText(boxX + RANK_COL_SCORE, y, line, color);
        }
        else
        {
            /* 空位：名次、占位符全部用深灰色 */
            swprintf(line, 128, L"%2d", i + 1);
            RankPutText(boxX + RANK_COL_RANK + 1, y, line, RANK_C_EMPTY);
            RankPutText(boxX + RANK_COL_NAME, y, L"----------", RANK_C_EMPTY);
            RankPutText(boxX + RANK_COL_SCORE, y, L"     -", RANK_C_EMPTY);
        }
    }

    /* 第 17 行：数据区下边框 */
    RankDrawDivider(boxX, boxY + 17, RANK_C_BORDER);

    /* 第 18~19 行：操作提示（黄色） */
    RankPutCentered(boxX, boxY + 18,
                    L"↑↓/W S 切换地图   Enter/Esc 返回主菜单",
                    RANK_C_HINT);
    RankPutCentered(boxX, boxY + 19,
                    L"F2 缩小  F3 放大  F4 自动缩放  F5 音效开关",
                    RANK_C_HINT);

    /* 第 20 行：下边框 */
    RankDrawDivider(boxX, boxY + RANK_BOX_H - 1, RANK_C_BORDER);

    /* 整个窗口一次性刷到控制台，切换地图不闪屏 */
    bufSize.X = (SHORT)viewW;
    bufSize.Y = (SHORT)viewH;
    WriteConsoleOutputW(out, g_rankBuffer, bufSize, bufPos, &target);
}
