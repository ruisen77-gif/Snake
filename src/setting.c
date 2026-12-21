#include <windows.h>
#include <stdio.h>
#include <wchar.h>

#include "setting.h"
#include "config.h"
#include "console.h"
#include "input.h"
#include "rank.h"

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

static const int g_cardX[3] = { 2, 19, 36 };
static const int g_cardY[2] = { 3, 12 };

// 当前选择状态
static int g_selectedMap = 0;
static int g_selectedLevel = 3;

// 当前排行榜
static RankTable g_settingRank;

// 当前控制台可视区域
static SMALL_RECT g_view;

/* ================= 控制台绘制工具 ================= */

// 设置文字颜色
static void SetColor(WORD color)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    SetConsoleTextAttribute(output, color);
}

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
        &written,
        NULL
    );
}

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

// 绘制右侧排行榜
static void RenderSettingRank(void)
{
    wchar_t line[128];

    int x = 55;
    int y = 3;

    SetColor(11);

    PutText(x, y++, L"+--------------------------+");
    PutText(x, y++, L"|       当前地图 TOP10      |");
    PutText(x, y++, L"+--------------------------+");

    SetColor(7);

    swprintf(
        line,
        128,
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

    SetColor(7);
}

/* ================= 地图卡片绘制 ================= */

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

/* ================= 速度选择绘制 ================= */

// 绘制五档速度选择条
static void RenderSpeed(void)
{
    wchar_t line[64];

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

    swprintf(
        line,
        64,
        L"当前间隔：%d ms",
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

    SetColor(7);
}

/* ================= 整体界面绘制 ================= */

// 绘制设置界面
static void SettingRender(void)
{
    ClearScreen();

    if (!UpdateView())
        return;

    SetColor(11);

    PutText(2, 0, L"==================== 贪 吃 蛇 ====================");

    SetColor(7);

    PutText(2, 1, L"游戏设置");
    PutText(55, 1, L"请选择地图和初始速度");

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

            return 1;
        }
    }

    return 0;
}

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
            return 1;
        }
    }

    return 0;
}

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
{
    if (mapIndex == NULL || level == NULL)
        return SETTING_CANCEL;

    // 默认选择第一张地图和第三档速度
    g_selectedMap = 0;
    g_selectedLevel = DEFAULT_LEVEL;

    LoadSettingRank(g_selectedMap);

    HideCursor();

    SettingRender();

    while (1)
    {
        Sleep(10);

        InputKey key = GetInput();

        MouseInput mouse;

        int needRender = 0;

        // ESC 返回主菜单
        if (key == INPUT_EXIT)
        {
            RestoreConsoleCursor();
            return SETTING_CANCEL;
        }

        // Enter 确认开始游戏
        if (key == INPUT_CONFIRM)
        {
            *mapIndex = g_selectedMap;
            *level = g_selectedLevel;

            RestoreConsoleCursor();

            return SETTING_CONFIRM;
        }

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

                return SETTING_CONFIRM;
            }
        }

        // 窗口缩放后重新绘制
        if (DisplayChanged())
            needRender = 1;

        if (needRender)
            SettingRender();
    }
}
