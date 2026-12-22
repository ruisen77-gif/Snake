#include <windows.h>
#include "menu.h"
#include "input.h"
#include <wchar.h>
#include "console.h"

static int menuDrawn = 0;
static int g_confirmed = 0;     //是否按下了确认

/* 是否存在可继续的游戏 */
static int g_canContinue = 0;

/* 设置继续游戏选项状态 */
void MenuSetCanContinue(int enabled)
{
    g_canContinue = enabled != 0;

    /* 清除菜单绘制缓存 */
    menuDrawn = 0;
}

 //初始化菜单
void MenuInit(MenuState *State)
{
    *State = MENU_START;    
    menuDrawn = 0;
    g_confirmed = 0;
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

void MenuRender(MenuState State, const wchar_t *playerName)
{
    static COORD marker;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD written;
    /* 上下移动时只改箭头，不清屏。 */
    if (menuDrawn)
    {
        int i;
        for (i = 0; i < MENU_COUNT; ++i)
        {
            COORD pos = {marker.X, (SHORT)(marker.Y + i)};
            if (!WriteConsoleOutputCharacterW(out, State == (MenuState)i ? L">" : L" ",
                                              1, pos, &written) || written != 1)
                break;
        }
        if (i == MENU_COUNT) return;
    }

    menuDrawn = 0;
    
    ClearScreen();
    
    CONSOLE_SCREEN_BUFFER_INFO info;
    
    if (!GetConsoleScreenBufferInfo(out, &info)) return;
    
    SMALL_RECT view = info.srWindow;
    
    int width = view.Right - view.Left + 1;
    int height = view.Bottom - view.Top + 1;
    
    /* 菜单总高度，包括标题、选项、分隔线和操作提示 */
    int total = MENU_COUNT + 8;

    /* 根据窗口高度计算菜单垂直居中的起始位置 */
    int top = view.Top + (height > total ?
                      (height - total) / 2 : 0);    
    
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
    
    CenterLine(out, view, top, bar);
    
    CenterLine(out, view, top + 1, L"SNAKE EVOLUTION");
    
    CenterLine(out, view, top + 2, bar);

    /* 创建缓冲区，用于存放玩家名称显示文字 */
    wchar_t playerInfo[64];
   
    // 玩家名称空指针保护
    if (playerName != NULL)
    {
        swprintf(playerInfo, 64, L"当前玩家：%ls", playerName);
    }
    else
    {
        swprintf(playerInfo, 64, L"当前玩家：未命名");
    }
    
    /* 在标题下方居中显示当前玩家名称 */
    CenterLine(out, view, top + 3, playerInfo);
    
    for (int i = 0; i < MENU_COUNT; ++i) {
        CenterLine(out, view, top + 4 + i, options[i]);
    }
        
    /* 根据菜单选项数量计算底部分隔线位置 */
    int bottom = top + 5 + MENU_COUNT;

    /* 绘制底部分隔线 */
    CenterLine(out, view, bottom, bar);

    /* 绘制操作提示 */
    CenterLine(out, view, bottom + 1,
               L"↑↓ 选择   ENTER 确认   ESC 退出");

    /* 绘制缩放功能提示 */
    wchar_t hint[80];

    if (MultiByteToWideChar(CP_UTF8, 0,
                            DisplayHint(), -1, hint, 80)) {
        CenterLine(out, view, bottom + 2, hint);
    }

    /* 确保窗口有足够的空间显示全部选项及选择箭头 */
    if (width >= 16 && height >= 4 + MENU_COUNT) {
        marker.X = (SHORT)(view.Left + (width >= 16 ? (width - 16) / 2 : 0));
        marker.Y = (SHORT)(top + 4);
        COORD pos = {marker.X, (SHORT)(marker.Y + State)};
        menuDrawn = WriteConsoleOutputCharacterW(out, L">", 1, pos, &written)
                    && written == 1;
    }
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

    menuDrawn = 0;                   // 本函数会清屏重画，通知主菜单下次必须整屏重绘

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