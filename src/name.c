#include <windows.h>
#include <wchar.h>

#include "name.h"                       // 本模块自己的头文件
#include "console.h"                    // ClearScreen / HideCursor / RestoreConsoleCursor

// 计算宽字符串在屏幕上占的列数：ASCII 1 列，汉字等 2 列
static int TextCols(const wchar_t *s)
{
    int cols = 0;
    for (int i = 0; s[i]; ++i)
        cols += (s[i] >= 0x4e00) ? 2 : 1;   // 常用汉字起始码位
    return cols;
}

// 在可视区第 y 行水平居中输出一行文字
static void CenterText(HANDLE out, SMALL_RECT view, int y, const wchar_t *line)
{
    int width = view.Right - view.Left + 1; // 可视区总列数
    int cols = TextCols(line);              // 本行占用列数
    int left;                               // 居中起始列
    COORD pos;                              // 光标目标位置
    DWORD written;                          // 实际写出的字符数

    if (y > view.Bottom)                    // 超出可视区不画
        return;
    if (y == view.Bottom)                   // 最后一行留一格，避免滚屏
        --width;

    left = view.Left + (width > cols ? (width - cols) / 2 : 0);
    pos.X = (SHORT)left;
    pos.Y = (SHORT)y;
    if (SetConsoleCursorPosition(out, pos))
        WriteConsoleW(out, line, (DWORD)wcslen(line), &written, NULL);
}

// 读取玩家名称，实现见 name.h 的说明
int ReadName(wchar_t *buf, int maxLen, NameMode mode)
{
    HANDLE in;                       // 标准输入句柄
    HANDLE out;                      // 标准输出句柄
    CONSOLE_SCREEN_BUFFER_INFO info; // 控制台缓冲区信息
    SMALL_RECT view;                 // 当前可视区
    COORD start;                     // 名字输入的起始位置
    INPUT_RECORD rec;                // 一条输入事件
    DWORD read;                      // 实际读取的事件数
    DWORD written;                   // 实际写出的字符数
    int height;                      // 可视区总行数
    int top;                         // 界面起始行
    int len;                         // 当前已输入字符数
    WCHAR ch;                        // 本次按键对应的字符

    // 参数防御：缓冲为空或放不下任何字符时直接失败
    if (buf == NULL || maxLen <= 1)
        return 0;

    buf[0] = L'\0';                  // 先清空缓冲
    len = 0;

    in = GetStdHandle(STD_INPUT_HANDLE);
    out = GetStdHandle(STD_OUTPUT_HANDLE);

    /*
     * 等待确认难度时按下的回车键松开，
     * 避免长按回车产生重复输入。
     */
    while (GetAsyncKeyState(VK_RETURN) & 0x8000) {
        Sleep(10);
    }

/* 清除之前菜单操作残留的键盘事件 */
if (!FlushConsoleInputBuffer(in))
{
    return 0;
}
    // 清屏后取当前可视区，界面按它居中
    ClearScreen();
    if (!GetConsoleScreenBufferInfo(out, &info))
        return 0;
    view = info.srWindow;
    height = view.Bottom - view.Top + 1;

    // 七行版面：标题 / 空行 / 输入行 / 空行 / 提示，整体垂直居中
    top = view.Top + (height > 7 ? (height - 7) / 2 : 0);
    
    /* 根据名称输入场景显示不同的标题和操作提示 */
    if (mode == NAME_INIT)
    {
        /* 首次启动游戏 */
        CenterText(out, view, top, L"请输入玩家名称");
        CenterText(out, view, top + 4,
            L"ENTER 进入主菜单    ESC 退出游戏");
    }
    else
    {
        /* 修改玩家名称 */
        CenterText(out, view, top, L"修改玩家名称");
        CenterText(out, view, top + 4,
            L"ENTER 确认修改    ESC 取消修改");
    }

    // 输入行提示语，用户输入的内容紧跟在其后
    CenterText(out, view, top + 2, L"玩家名称：");

    // 写完提示语后取光标位置，作为名字的起点
    if (!GetConsoleScreenBufferInfo(out, &info))
        return 0;
    start = info.dwCursorPosition;

    RestoreConsoleCursor();          // 输入阶段显示光标，用户能看到插入点

    for (;;)
    {
        /* 读取失败时退出，防止持续读取失败造成死循环 */
        if (!ReadConsoleInputW(in, &rec, 1, &read)
        || read != 1) {
            HideCursor();
            return 0;
        }
    
        if (rec.EventType != KEY_EVENT)          // 只看键盘事件
            continue;
        if (!rec.Event.KeyEvent.bKeyDown)        // 只看按下，松开事件忽略
            continue;

        ch = rec.Event.KeyEvent.uChar.UnicodeChar;

        // 回车：输入结束
        /* 按下回车键时检查名称是否合法 */
        if (ch == L'\r')
        {
            int valid = 0;
        
            /* 检查是否至少存在一个非空白字符 */
            for (int i = 0; i < len; i++)
            {
                if (buf[i] != L' ' &&
                    buf[i] != L'\t' &&
                    buf[i] != L'\u3000')
                {
                    valid = 1;
                    break;
                }
            }
        
            /* 名称有效，完成输入 */
            if (valid)
            {
                /* 等待回车键松开，避免主菜单重复响应 */
                while (GetAsyncKeyState(VK_RETURN) & 0x8000)
                {
                    Sleep(10);
                }
            
                break;
            }

            /* 名称为空，继续等待输入 */
            continue;
        }

        /* ESC：取消名称输入 */
        if (ch == L'\x1b')
        {
            /* 等待ESC松开，避免返回主菜单后误触退出 */
            while (GetAsyncKeyState(VK_ESCAPE) & 0x8000)
            {
                Sleep(10);
            }
        
            HideCursor();
            return 0;
        }

        // 退格：删掉最后一个字符
        if (ch == L'\b')
        {
            if (len > 0)
            {
                --len;
                buf[len] = L'\0';
            }
        }
        // 其他控制字符（Tab、方向键等）忽略
        else if (ch < 0x20)
        {
            continue;
        }
        else
        {
            // 缓冲已满，不再接收新字符
            if (len >= maxLen - 1)
                continue;
            buf[len++] = ch;
            buf[len] = L'\0';
        }

        // 重画整行名字：先刷空格清掉旧内容，再从起点重新写出
        DWORD cells = (DWORD)(view.Right - start.X + 1);
        FillConsoleOutputCharacterW(out, L' ', cells, start, &written);
        SetConsoleCursorPosition(out, start);
        if (len > 0)
            WriteConsoleW(out, buf, (DWORD)len, &written, NULL);
    }

    HideCursor();                                // 输入结束恢复隐藏光标
    
    return 1;
}
