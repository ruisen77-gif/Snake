#include <windows.h>
#include "menu.h"
#include "input.h"
#include <wchar.h>
#include "console.h"
#include "sound.h"

static int g_confirmed = 0;     //是否按下了确认

/* 是否存在可继续的游戏 */
static int g_canContinue = 0;
/* 菜单是否已完整绘制过，用于避免切选项时闪屏 */
static int g_menuDrawn = 0;
/* 上次绘制时的窗口区域 */
static SMALL_RECT g_menuView = {0};

/* 设置继续游戏选项状态 */
void MenuSetCanContinue(int enabled)
{
    int value = enabled != 0;

    /* 可用状态变化时强制整屏重绘 */
    if (g_canContinue != value)
    {
        g_canContinue = value;
        g_menuDrawn = 0;
    }
}


 //初始化菜单
void MenuInit(MenuState *State)
{
    *State = MENU_START;    
    g_confirmed = 0;
    g_menuDrawn = 0;   /* 进入菜单时强制整屏重绘 */
}
             

/* 按控制台显示列居中。菜单中的汉字占两列，ASCII 占一列。 */
static void CenterLine(HANDLE out, SMALL_RECT view, int y, const wchar_t *line)
{
    int width = view.Right - view.Left + 1;
    int cells = 0, count = 0;
    if (y > view.Bottom) return;
    if (y == view.Bottom) --width; /* 防止写满最后一行触发滚屏 */
    while (line[count])
    {
        int step = line[count] >= 0x4e00 ? 2 : 1;
        if (cells + step > width) break;
        cells += step;
        ++count;
    }
    COORD pos = {(SHORT)(view.Left + (width - cells) / 2), (SHORT)y};
    DWORD written;
    if (count && SetConsoleCursorPosition(out, pos))
        WriteConsoleW(out, line, count, &written, NULL);
}

/* 【新增】计算宽字符串占用的显示列数：ASCII 1 列，中文和全角符号 2 列 */
static int WideCols(const wchar_t *s)
{
    int cols = 0;
    for (int i = 0; s != NULL && s[i] != L'\0'; i++)
        cols += (s[i] >= 0x4e00 || s[i] >= 0xff00) ? 2 : 1;
    return cols;
}

/* 【新增】在指定坐标写一段带颜色的文字 */
static void PutColoredAt(HANDLE out, int x, int y, const wchar_t *s, WORD color)
{
    COORD pos = {(SHORT)x, (SHORT)y};
    DWORD written;

    if (s == NULL || s[0] == L'\0')
        return;

    SetConsoleTextAttribute(out, color);
    if (SetConsoleCursorPosition(out, pos))
        WriteConsoleW(out, s, (DWORD)wcslen(s), &written, NULL);
}

/* 【新增】带颜色按显示列居中输出一行 */
static void CenterLineColored(HANDLE out, SMALL_RECT view, int y,
                              const wchar_t *line, WORD color)
{
    int width = view.Right - view.Left + 1;
    int cols = WideCols(line);

    if (y < view.Top || y > view.Bottom)
        return;
    if (y == view.Bottom)
        --width;
    if (width < cols)
        cols = width;

    PutColoredAt(out, view.Left + (width > cols ? (width - cols) / 2 : 0),
                 y, line, color);
}

void MenuRender(MenuState State, const wchar_t *playerName)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    SMALL_RECT view;
    int width, height, total, top, bottom;
    const wchar_t *bar = L"=====================================";
    /* 菜单选项顺序必须与MenuState枚举保持一致 */
    const wchar_t *options[MENU_COUNT] =
    {
        L"开始游戏",
        g_canContinue ? L"继续游戏" : L"继续（无）",
        L"玩法说明",
        L"查看排行榜",
        L"修改名称",
        L"退出游戏"
    };

    /* 统一配色：标题亮青、普通文字灰白、选中亮绿、禁用深灰、提示黄色 */
    const WORD C_TITLE    = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    const WORD C_NORMAL   = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    const WORD C_SELECT   = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    const WORD C_DISABLED = FOREGROUND_INTENSITY;
    const WORD C_HINT     = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    const WORD C_NAME     = FOREGROUND_GREEN | FOREGROUND_INTENSITY;

    if (!GetConsoleScreenBufferInfo(out, &info))
        return;

    view = info.srWindow;

    /* 只有第一次进入或窗口尺寸变化时才清屏；
       方向键切换只原位覆盖文字，避免整屏闪烁 */
    if (!g_menuDrawn ||
        g_menuView.Left != view.Left || g_menuView.Top != view.Top ||
        g_menuView.Right != view.Right || g_menuView.Bottom != view.Bottom)
    {
        ClearScreen();
        g_menuView = view;
        g_menuDrawn = 1;
    }

    width = view.Right - view.Left + 1;
    height = view.Bottom - view.Top + 1;


    /* 菜单总高度，包括标题、选项、分隔线和操作提示 */
    total = MENU_COUNT + 8;

    /* 根据窗口高度计算菜单垂直居中的起始位置 */
    top = view.Top + (height > total ? (height - total) / 2 : 0);

    /* 标题：与名称输入界面保持相同的分隔线 + 英文标题风格，亮青色 */
    CenterLineColored(out, view, top, bar, C_TITLE);
    CenterLineColored(out, view, top + 1, L"SNAKE EVOLUTION", C_TITLE);
    CenterLineColored(out, view, top + 2, bar, C_TITLE);

    /* 当前玩家：提示文字灰白，玩家名称亮绿 */
    {
        const wchar_t *label = L"当前玩家：";
        const wchar_t *name = (playerName != NULL && playerName[0] != L'\0')
                              ? playerName : L"未命名";
        int cols = WideCols(label) + WideCols(name);
        int start;

        if (width < cols)
            cols = width;
        start = view.Left + (width > cols ? (width - cols) / 2 : 0);

        PutColoredAt(out, start, top + 3, label, C_NORMAL);
        PutColoredAt(out, start + WideCols(label), top + 3, name,
                     (playerName != NULL && playerName[0] != L'\0')
                     ? C_NAME : C_DISABLED);
    }

    /* 菜单选项：选中项前加 "> " 并用亮绿色，禁用项深灰色 */
    for (int i = 0; i < MENU_COUNT; ++i)
    {
        wchar_t line[128];
        int disabled = (i == MENU_CONTINUE && !g_canContinue);
        WORD color = disabled ? C_DISABLED
                              : (State == (MenuState)i ? C_SELECT : C_NORMAL);

        swprintf(line, 128, L"%ls %ls",
                 State == (MenuState)i ? L">" : L" ",
                 options[i]);
        CenterLineColored(out, view, top + 4 + i, line, color);
    }

    /* 根据菜单选项数量计算底部分隔线位置 */
    bottom = top + 5 + MENU_COUNT;

    /* 底部分隔线：普通边框灰白色 */
    CenterLineColored(out, view, bottom, bar, C_NORMAL);

    /* 操作提示：黄色 */
    CenterLineColored(out, view, bottom + 1,
                      L"↑↓ 选择   ENTER 确认   ESC 退出", C_HINT);

    /* 缩放和音效提示：黄色 */
    wchar_t hint[80];
    if (MultiByteToWideChar(CP_UTF8, 0,
                            DisplayHint(), -1, hint, 80))
        CenterLineColored(out, view, bottom + 2, hint, C_HINT);

    /* 恢复默认颜色，避免颜色残留到后续界面 */
    SetConsoleTextAttribute(out, C_NORMAL);
}


//输入处理菜单
void MenuHandleInput(MenuState *State, InputKey key)
{
    switch (key)
    {
        case INPUT_UP:

            do
            {
                *State = (MenuState)(
                    (*State + MENU_COUNT - 1)
                    % MENU_COUNT
                );

            } while (*State == MENU_CONTINUE &&
                     !g_canContinue);

            break;

        case INPUT_DOWN:

            do
            {
                *State = (MenuState)(
                    (*State + 1) % MENU_COUNT
                );

            } while (*State == MENU_CONTINUE &&
                     !g_canContinue);

            break;

        case INPUT_CONFIRM:

            if (*State == MENU_CONTINUE &&
                !g_canContinue)
            {
                break;
            }

            g_confirmed = 1;

            break;

        case INPUT_EXIT:

            *State = MENU_EXIT;
            g_confirmed = 1;

            break;

        default:
            break;
    }
}

//是否按下了确认
int MenuIsConfirmed(void)
{
    return g_confirmed;
}   

//清空确认标志
void MenuClearConfirmed(void)
{
    g_confirmed = 0;
}                          

/*
 * 局部刷新设置界面的选项
 * 只更新原选项和新选项，避免反复清屏
 */
static void UpdateSettingItem(
    HANDLE out,
    SMALL_RECT view,
    int top,
    const wchar_t *items[],
    int oldIndex,
    int newIndex)
{
    wchar_t line[128];

    /* 清除原选项的选择标记 */
    swprintf(line, 128, L"  %ls", items[oldIndex]);

    CenterLine(out, view, top + 2 + oldIndex, line);

    /* 在新选项前显示选择标记 */
    swprintf(line, 128, L"> %ls", items[newIndex]);

    CenterLine(out, view, top + 2 + newIndex, line);
}

// 通用选项选择器
// title：界面标题；items：选项文本数组；count：选项个数；def：默认选中下标
// 返回选中的下标 0 ~ count-1；用户按 ESC 返回 -1
int ChooseSetting(const wchar_t *title, const wchar_t *items[], int count, int def)
{
    HANDLE out;                      // 标准输出句柄
    CONSOLE_SCREEN_BUFFER_INFO info; // 控制台缓冲区信息
    SMALL_RECT view;                 // 当前可视区
    int height;                      // 可视区总行数
    int total;                       // 界面总行数
    int top;                         // 界面起始行
    int select;                      // 当前选中下标
    int dirty;                       // 是否需要整屏重画
    int i;                           // 循环变量
    int oldSelect;                   // 保存切换前的选项下标

    // 参数防御，非法时直接返回 ESC 的结果
    if (title == NULL || items == NULL || count <= 0)
        return -1;



    out = GetStdHandle(STD_OUTPUT_HANDLE);

    // 默认下标夹到合法范围内，防止越界
    select = def;
    if (select < 0)
        select = 0;
    if (select >= count)
        select = count - 1;

    // 界面行数 = 标题 1 行 + 空行 1 行 + 选项 count 行 + 空行 1 行 + 提示 1 行
    total = count + 4;

    dirty = 1;                       // 第一次进入一定要画一次

    for (;;)
    {
        // 需要重画时，整个界面重新居中绘制
        if (dirty)
        {
            ClearScreen();
            /* 获取失败时退出，避免使用未初始化的坐标 */
            if (!GetConsoleScreenBufferInfo(out, &info))
                return -1;

            {
                view = info.srWindow;
                height = view.Bottom - view.Top + 1;

                // 垂直居中，界面比可视区高时从顶部开始
                top = view.Top + (height > total ? (height - total) / 2 : 0);

                // 标题行
                CenterLine(out, view, top, title);

                // 选项列表：选中项前面加 > 号，未选中项用空格占位保持对齐
                for (i = 0; i < count; ++i)
                {
                    wchar_t line[128];
                    swprintf(line, 128, L"%ls %ls", i == select ? L">" : L" ", items[i]);
                    CenterLine(out, view, top + 2 + i, line);
                }

                // 底部操作提示
                CenterLine(out, view, top + total - 1,
                           L"↑↓ 选择    ENTER 确认    ESC 返回");
            }
            dirty = 0;
        }

        // 轮询键盘，10ms 一次，不让 CPU 空转
        Sleep(10);

        // 根据按键更新界面状态
        switch (GetInput())
        {
            case INPUT_UP:
            {
                /* 保存上一次选中的位置 */
                oldSelect = select;
            
                /* 向上循环选择 */
                select = (select + count - 1) % count;
            
                /* 只刷新发生变化的两个选项 */
                UpdateSettingItem(out, view, top, items,
                                  oldSelect, select);
                
                break;
            }
            
            case INPUT_DOWN:
            {
                /* 保存上一次选中的位置 */
                oldSelect = select;
            
                /* 向下循环选择 */
                select = (select + 1) % count;
            
                /* 只刷新发生变化的两个选项 */
                UpdateSettingItem(out, view, top, items,
                                  oldSelect, select);
                
                break;
            }

            case INPUT_CONFIRM:                     // 确认，返回当前下标
                return select;

            case INPUT_EXIT:                        // ESC，返回 -1 表示取消
                return -1;

            default:                                // 其他按键忽略
                break;
        }
    }
}

/* ================= 玩法说明界面 ================= */

/*
 * 功能：显示游戏玩法说明
 *
 * Enter / ESC：返回主菜单
 * F2 / F3 / F4：调整显示大小
 * F5：切换音效
 */
void ShowHelp(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);

    CONSOLE_SCREEN_BUFFER_INFO info;

    SMALL_RECT view;

    int needRender = 1;

    /* 玩法说明内容 */
    const wchar_t *lines[] =
    {
        L"==========================================",
        L"HOW TO PLAY",
        L"游 戏 玩 法 说 明",
        L"==========================================",

        L"",

        L"【基本操作】",
        L"W / A / S / D 或方向键控制蛇身移动",
        L"SPACE 暂停或继续游戏",
        L"ESC 返回主菜单并保留当前进度",
        L"数字键 1~5：在游戏设置中选择初始速度",

        L"",

        L"【食物规则】",
        L"白色食物：增加10分，蛇身增长一格",
        L"每吃3个白色食物，有机会生成红色食物",
        L"红色食物：限时8秒，奖励20至100分",
        L"越早吃到红色食物，获得的分数越高",

        L"",

        L"【地图规则】",
        L"方寸围城不可穿墙，其余五张地图可以穿墙",
        L"撞击灰色障碍物或自身会导致游戏失败",
        L"占满地图所有可用格子即可获得胜利",

        L"",

        L"F2 缩小   F3 放大   F4 自动缩放   F5 音效",

        L"==========================================",
        L"按 ENTER 或 ESC 返回主菜单"
    };

    /* 自动计算总行数 */
    int count = (int)(sizeof(lines) / sizeof(lines[0]));

    /* 保存原有控制台颜色 */
    if (!GetConsoleScreenBufferInfo(out, &info))
    {
        return;
    }

    WORD oldColor = info.wAttributes;

    /* 隐藏光标 */
    HideCursor();

    while (1)
    {
        /* 仅在需要时重新绘制 */
        if (needRender)
        {
            ClearScreen();

            /* 获取当前控制台窗口信息 */
            if (!GetConsoleScreenBufferInfo(out, &info))
            {
                break;
            }

            view = info.srWindow;

            /* 获取窗口高度 */
            int height = view.Bottom - view.Top + 1;

            /* 计算垂直居中位置 */
            int top = view.Top;

            if (height > count)
            {
                top += (height - count) / 2;
            }

            /* 逐行绘制说明内容 */
            for (int i = 0; i < count; i++)
            {
                /* 防止超出窗口范围 */
                if (top + i > view.Bottom)
                {
                    break;
                }

                                /* 标题及分隔线：亮青色 */
                if (i <= 3 || i == 23)
                {
                    SetConsoleTextAttribute(out, 11);
                }

                /* 分类标题：亮绿色 */
                else if (i == 5 || i == 11 || i == 17)
                {
                    SetConsoleTextAttribute(out, 10);
                }

                /* 红色食物说明：亮红色 */
                else if (i == 14 || i == 15)
                {
                    SetConsoleTextAttribute(out, 12);
                }

                /* 快捷键和返回提示：黄色 */
                else if (i == 22 || i == 24)
                {
                    SetConsoleTextAttribute(out, 14);
                }


                /* 普通说明文字：白色 */
                else
                {
                    SetConsoleTextAttribute(out, 7);
                }

                /* 居中输出当前行 */
                CenterLine(out, view, top + i, lines[i]);
            }

            /* 恢复原控制台颜色 */
            SetConsoleTextAttribute(out, oldColor);

            needRender = 0;
        }

        Sleep(10);

        /* 获取键盘输入 */
        InputKey key = GetInput();

        /* 返回主菜单 */
        if (key == INPUT_CONFIRM || key == INPUT_EXIT)
        {
            SoundPlay(SOUND_CONFIRM);

            break;
        }

        /* 缩小窗口 */
        if (key == INPUT_ZOOM_OUT)
        {
            ScaleDisplay(-1);

            needRender = 1;
        }

        /* 放大窗口 */
        else if (key == INPUT_ZOOM_IN)
        {
            ScaleDisplay(1);

            needRender = 1;
        }

        /* 自动缩放 */
        else if (key == INPUT_AUTO)
        {
            ScaleDisplay(0);

            needRender = 1;
        }

        /* 切换音效 */
        else if (key == INPUT_SOUND)
        {
            SoundSetEnabled(!SoundIsEnabled());

            if (SoundIsEnabled())
            {
                SoundPlay(SOUND_CONFIRM);
            }
        }

        /* 检查窗口尺寸变化 */
        if (DisplayChanged())
        {
            needRender = 1;
        }
    }

    /* 恢复控制台颜色 */
    SetConsoleTextAttribute(out, oldColor);
}