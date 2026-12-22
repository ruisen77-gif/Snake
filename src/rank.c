#include "rank.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "console.h"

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

#define RANK_NAME_COL   12           // 名字列固定显示宽度（按列算，不是字符数）
#define RANK_BAR_COLS   37           // 分隔线显示宽度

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

void RankInit(RankTable *rt)//初始化排行榜
{
    rt->valid_num = 0;
    //遍历数组，初始化每一条记录
    for (int i = 0;i < RANK_MAX;i++)
    {
        rt->data[i].name[0] = L'\0';
        rt->data[i].score = 0;
    }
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

// 从文件读取排行榜；文件不存在、格式不对或内容损坏时，初始化成空榜
void RankLoad(RankTable *rt, const wchar_t *filename)
{
    if (rt == NULL || filename == NULL)
        return;

    // 二进制读模式，_wfopen 支持宽字符文件名
    FILE *fp = _wfopen(filename, L"rb");
    if (fp == NULL)
    {
        // 第一次运行时文件不存在，当成空榜处理
        RankInit(rt);
        return;
    }

    // 先读有效记录条数
    if (fread(&rt->valid_num, sizeof(int), 1, fp) != 1)
    {
        fclose(fp);
        RankInit(rt);
        return;
    }

    // 条数必须落在合法范围，否则判定文件损坏
    if (rt->valid_num < 0 || rt->valid_num > RANK_MAX)
    {
        fclose(fp);
        RankInit(rt);
        return;
    }

    // 读取整张表；读取条数不足说明文件不完整
    if (fread(rt->data, sizeof(RankItem), RANK_MAX, fp) != RANK_MAX)
    {
        fclose(fp);
        RankInit(rt);
        return;
    }
    fclose(fp);

    // 【新增】给每个名字兜底补结束符，防止旧数据没有 '\0' 导致越界
    for (int i = 0; i < rt->valid_num; i++)
        rt->data[i].name[NAME_LEN - 1] = L'\0';
}

// 把排行榜保存到文件
void RankSave(const RankTable *rt, const wchar_t *filename)
{
    if (rt == NULL || filename == NULL)
        return;

    // 二进制写模式，宽字符文件名
    FILE *fp = _wfopen(filename, L"wb");
    if (fp == NULL)
        return;

    fwrite(&rt->valid_num, sizeof(int), 1, fp);         // 写入有效条数
    fwrite(rt->data, sizeof(RankItem), RANK_MAX, fp);   // 写入整张表
    fclose(fp);
}


// 计算宽字符串在屏幕上占的列数：ASCII 1 列，汉字等 2 列
static int TextCols(const wchar_t *s)
{
    int cols = 0;
    for (int i = 0; s[i]; ++i)
        cols += (s[i] >= 0x4e00) ? 2 : 1;   // 常用汉字起始码位，够本项目使用
    return cols;
}

// 把字符串按显示宽度右补空格，凑成固定列宽，保证上下对齐
static void PadRight(wchar_t *dst, int cap, const wchar_t *src, int width)
{
    int n = 0;                       // 已写入的字符数
    int used = 0;                    // 已占用的显示列数

    // 逐个拷贝字符，同时累计显示列数，超出目标宽度就停
    for (int i = 0; src[i] && n < cap - 1; ++i)
    {
        int step = (src[i] >= 0x4e00) ? 2 : 1;  // 汉字占 2 列
        if (used + step > width)     // 再加一个字符就超宽，直接截断
            break;
        dst[n++] = src[i];
        used += step;
    }

    // 不足宽度的部分用空格补齐，保证后面分数的列位置固定
    while (used < width && n < cap - 1)
    {
        dst[n++] = L' ';
        ++used;
    }
    dst[n] = L'\0';                  // 手动补宽字符结束符
}

// 在可视区的第 y 行水平居中输出一行文字
// 与 menu.c 的 CenterLine 逻辑一致：先算显示宽度，再算起始列
static void CenterLine(HANDLE out, SMALL_RECT view, int y, const wchar_t *line)
{
    int width = view.Right - view.Left + 1; // 可视区总列数
    int cols = TextCols(line);              // 本行占用列数
    int left;                               // 居中后的起始列
    COORD pos;
    DWORD written;

    if (y > view.Bottom)                    // 超出可视区就不画
        return;
    if (y == view.Bottom)                   // 最后一行留一格，避免触发滚屏
        --width;

    // 计算居中起点列，文字比可视区还宽时从最左边开始
    left = view.Left + (width > cols ? (width - cols) / 2 : 0);

    pos.X = (SHORT)left;
    pos.Y = (SHORT)y;
    if (SetConsoleCursorPosition(out, pos)) // 定位到起始列
        WriteConsoleW(out, line, (DWORD)wcslen(line), &written, NULL);  // 整行写出
}

// 拼一行成绩：名次 + 名字（定宽）+ 分数（右对齐）
static void BuildRow(wchar_t *dst, int cap, int rank, const wchar_t *name, int score)
{
    wchar_t nameCell[64];            // 定宽的名字单元格

    // 名字先补齐到固定列宽，保证分数列对齐
    PadRight(nameCell, 64, name, RANK_NAME_COL);

    // 名次占 2 列，名字列固定宽，分数右对齐 5 列
    swprintf(dst, cap, L"%2d   %ls %5d", rank, nameCell, score);
}

// 在控制台居中渲染排行榜
// mapType 只用于显示标题和提示，不参与数据读取
void RankRender(const RankTable *rt, int mapType)
{
    HANDLE out;                      // 标准输出句柄
    CONSOLE_SCREEN_BUFFER_INFO info; // 控制台缓冲区信息
    SMALL_RECT view;                 // 当前可视区
    const wchar_t *mapName;          // 当前地图名称
    const wchar_t *bar;              // 分隔线
    wchar_t line[128];               // 单行文本缓冲
    int height;                      // 可视区总行数
    int top;                         // 整个界面的起始行
    int y;                           // 当前绘制行
    int i;                           // 循环变量

    if (rt == NULL)
        return;

    out = GetStdHandle(STD_OUTPUT_HANDLE);

    // 先清屏，画面整体重画，和 MenuRender 的做法一致
    ClearScreen();

    // 取当前可视区，所有居中计算都以它为准
    if (!GetConsoleScreenBufferInfo(out, &info))
        return;
    view = info.srWindow;

    // 整个界面共 19 行，垂直方向居中
    height = view.Bottom - view.Top + 1;
    top = view.Top + (height > 19 ? (height - 19) / 2 : 0);

    // 取地图名，非法类型给个兜底文字，避免标题出现空
    mapName = RankMapName(mapType);
    if (mapName == NULL)
        mapName = L"未知地图";

    bar = L"=====================================";
    y = top;

    // 第 1~3 行：上边框 + 标题（带地图名） + 上边框
    CenterLine(out, view, y++, bar);
    swprintf(line, 128, L"排 行 榜  TOP10  —  %ls", mapName);
    CenterLine(out, view, y++, line);
    CenterLine(out, view, y++, bar);

    // 第 4 行：空行
    ++y;

    // 第 5~6 行：表头 + 分隔线
    {
        wchar_t nameCell[64];        // 表头的名字列，同样按固定宽度排版
        PadRight(nameCell, 64, L"玩家名称", RANK_NAME_COL);
        swprintf(line, 128, L"%2ls   %ls %5ls", L"排名", nameCell, L"分数");
        CenterLine(out, view, y++, line);
    }
    CenterLine(out, view, y++, L"-----------------------------");

    // 第 7~16 行：固定 10 条记录，不足的用 ------ 占位
    for (i = 0; i < RANK_MAX; ++i)
    {
        if (i < rt->valid_num)
        {
            // 有效记录：显示真实名字和分数
            BuildRow(line, 128, i + 1, rt->data[i].name, rt->data[i].score);
        }
        else
        {
            // 空位：统一显示占位符，保持行数固定，界面不跳动
            BuildRow(line, 128, i + 1, L"------", 0);
        }
        CenterLine(out, view, y++, line);
    }

    // 第 17~19 行：空行 + 下边框 + 操作提示
    ++y;
    CenterLine(out, view, y++, bar);
    CenterLine(out, view, y++, L"↑↓ 切换地图    ENTER / ESC 返回主菜单");
}