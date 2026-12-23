#include <windows.h>
#include <wchar.h>

#include "name.h"                       // 本模块自己的头文件
#include "console.h"                    // ClearScreen / HideCursor / RestoreConsoleCursor

/* ================= 名称输入界面配置 ================= */

/* 界面配色（与主菜单、排行榜统一） */
#define NAME_C_TITLE    (FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)   /* 亮青色：标题 */
#define NAME_C_BORDER   (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)        /* 灰白色：边框和普通文字 */
#define NAME_C_TEXT     (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)        /* 灰白色：说明文字 */
#define NAME_C_INPUT    (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)        /* 白色：正在输入的名称 */
#define NAME_C_HINT     (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)   /* 黄色：操作提示 */

/* 输入框最小/最大字符区宽度，防止窗口过小时越界 */
#define NAME_FIELD_MIN  12
#define NAME_FIELD_MAX  40

/* 计算字符串在屏幕上占的列数：ASCII 1 列，汉字和全角符号 2 列 */
static int TextCols(const wchar_t *s)
{
    int cols = 0;
    for (int i = 0; s[i]; ++i)
        cols += (s[i] >= 0x4e00 || s[i] >= 0xff00) ? 2 : 1;
    return cols;
}

/* 计算单个字符宽度，供输入时判断是否超出输入框 */
static int CharCols(wchar_t ch)
{
    return (ch >= 0x4e00 || ch >= 0xff00) ? 2 : 1;
}

/* 在可视区第 y 行水平居中输出一段带颜色的文字 */
static void CenterText(HANDLE out, SMALL_RECT view, int y, const wchar_t *line, WORD color)
{
    int width = view.Right - view.Left + 1; // 可视区总列数
    int cols = TextCols(line);              // 本行占用列数
    int left;                               // 居中起始列
    COORD pos;                              // 光标目标位置
    DWORD written;                          // 实际写出的字符数

    if (y > view.Bottom || y < view.Top)    // 超出可视区不画
        return;
    if (y == view.Bottom)                   // 最后一行留一格，避免滚屏
        --width;

    left = view.Left + (width > cols ? (width - cols) / 2 : 0);
    pos.X = (SHORT)left;
    pos.Y = (SHORT)y;
    SetConsoleTextAttribute(out, color);
    if (SetConsoleCursorPosition(out, pos))
        WriteConsoleW(out, line, (DWORD)wcslen(line), &written, NULL);
}

/* 画输入框的一条横边框：+--------+ */
static void DrawBoxLine(HANDLE out, int x, int y, int fieldCols, WORD color)
{
    wchar_t line[NAME_FIELD_MAX + 8];       // 边框文本缓冲
    int total = fieldCols + 4;              // 左右各一列 '|' + 左右各一列空格
    COORD pos = {(SHORT)x, (SHORT)y};
    DWORD written;

    line[0] = L'+';
    for (int i = 1; i < total - 1; i++)
        line[i] = L'-';
    line[total - 1] = L'+';
    line[total] = L'\0';

    SetConsoleTextAttribute(out, color);
    if (SetConsoleCursorPosition(out, pos))
        WriteConsoleW(out, line, (DWORD)wcslen(line), &written, NULL);
}

/* 只重画输入区这一行：清掉旧内容 -> 写出亮绿色名称 -> 把光标放到末尾 */
static void RedrawField(HANDLE out, int fieldX, int fieldY, int fieldCols,
                        const wchar_t *buf, int usedCols)
{
    COORD pos = {(SHORT)fieldX, (SHORT)fieldY};
    DWORD written;

    /* 先用普通灰白色把整个输入区刷成空格，避免旧字符残留 */
    FillConsoleOutputCharacterW(out, L' ', (DWORD)fieldCols, pos, &written);
    FillConsoleOutputAttribute(out, NAME_C_TEXT, (DWORD)fieldCols, pos, &written);

    /* 【新增】写文字前把光标移回输入区起点，否则会从上次光标位置开始写导致整体右移 */
    SetConsoleCursorPosition(out, pos);

    /* 正在输入的名称用亮绿色显示 */
    SetConsoleTextAttribute(out, NAME_C_INPUT);
    if (buf[0] != L'\0')
        WriteConsoleW(out, buf, (DWORD)wcslen(buf), &written, NULL);

    /* 光标停在已输入内容后面，用户能看清插入点 */
    pos.X = (SHORT)(fieldX + usedCols);
    SetConsoleCursorPosition(out, pos);
}

/*
 * 读取玩家名称，实现见 name.h 的说明
 * 界面整体居中，标题与主菜单风格一致，输入框带清晰边框
 */
int ReadName(wchar_t *buf, int maxLen, NameMode mode)
{
    HANDLE in;                       // 标准输入句柄
    HANDLE out;                      // 标准输出句柄
    CONSOLE_SCREEN_BUFFER_INFO info; // 控制台缓冲区信息
    SMALL_RECT view;                 // 当前可视区
    DWORD oldMode = 0;               // 原控制台输入模式
    int modeSaved = 0;               // 是否成功保存并修改了输入模式
    WORD oldColor = 0;               // 原控制台文字颜色
    int haveColor = 0;               // 是否成功保存了颜色
    INPUT_RECORD rec;                // 一条输入事件
    DWORD read;                      // 实际读取的事件数
    int viewW;                       // 可视区宽度
    int height;                      // 可视区高度
    int top;                         // 界面起始行
    int len;                         // 当前已输入字符数
    int usedCols;                    // 当前已输入内容占用的显示列数
    int fieldCols;                   // 输入区可用列数
    int boxX;                        // 输入框左边列
    int fieldX;                      // 输入区起始列
    int fieldY;                      // 输入区所在行
    int result = 0;                  // 返回值：1 成功，0 取消/失败
    WCHAR ch;                        // 本次按键对应的字符

    // 参数防御：缓冲为空或放不下任何字符时直接失败
    if (buf == NULL || maxLen <= 1)
        return 0;

    buf[0] = L'\0';                  // 先清空缓冲
    len = 0;
    usedCols = 0;

    in = GetStdHandle(STD_INPUT_HANDLE);
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (in == INVALID_HANDLE_VALUE || in == NULL ||
        out == INVALID_HANDLE_VALUE || out == NULL)
        return 0;

    /*
     * 保存原输入模式并临时关闭行输入、回显、快速编辑，
     * 这样 ReadConsoleInputW 可以逐键读取中英文并按自己的方式回显；
     * 所有退出路径都会在函数末尾恢复原输入模式。
     */
    if (GetConsoleMode(in, &oldMode))
    {
        DWORD mode = oldMode;
        mode &= ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT |
                  ENABLE_PROCESSED_INPUT | ENABLE_MOUSE_INPUT |
                  ENABLE_WINDOW_INPUT);
        mode |= ENABLE_EXTENDED_FLAGS;
        mode &= ~ENABLE_QUICK_EDIT_MODE;
        if (SetConsoleMode(in, mode))
            modeSaved = 1;
    }

    /* 保存原有文字颜色，退出时还原 */
    if (GetConsoleScreenBufferInfo(out, &info))
    {
        oldColor = info.wAttributes;
        haveColor = 1;
    }

    /*
     * 等待进入本界面前按下的回车键松开，
     * 避免长按回车产生重复输入。
     */
    while (GetAsyncKeyState(VK_RETURN) & 0x8000)
        Sleep(10);

    /* 清除之前菜单操作残留的键盘事件 */
    FlushConsoleInputBuffer(in);

    // 清屏后取当前可视区，界面按它居中
    ClearScreen();
    if (!GetConsoleScreenBufferInfo(out, &info))
        goto cleanup;
    view = info.srWindow;
    viewW = view.Right - view.Left + 1;
    height = view.Bottom - view.Top + 1;
    if (viewW <= 0 || height <= 0)
        goto cleanup;

    /* 输入区宽度按最大名称长度与窗口宽度计算，保证不超出窗口、内容不超出输入框 */
    fieldCols = (maxLen - 1) * 2;
    if (fieldCols > NAME_FIELD_MAX)
        fieldCols = NAME_FIELD_MAX;
    if (fieldCols < NAME_FIELD_MIN)
        fieldCols = NAME_FIELD_MIN;
    if (fieldCols > viewW - 6)
        fieldCols = viewW - 6;
    if (fieldCols < 2)
        fieldCols = 2;

    /* 十一行版面：标题(3) / 空行 / 场景说明 / 空行 / 输入框(3) / 空行 / 操作提示，整体垂直居中 */
    top = view.Top + (height > 11 ? (height - 11) / 2 : 0);
    boxX = view.Left + (viewW > fieldCols + 4 ? (viewW - (fieldCols + 4)) / 2 : 0);
    fieldX = boxX + 2;               // 左边框 + 1 格内边距
    fieldY = top + 7;                // 输入框中间那一行

    /* 标题：与主菜单保持相同的分隔线 + 英文标题风格 */
    CenterText(out, view, top,
               L"=====================================", NAME_C_TITLE);
    CenterText(out, view, top + 1,
               L"SNAKE EVOLUTION", NAME_C_TITLE);
    CenterText(out, view, top + 2,
               L"=====================================", NAME_C_TITLE);

    /* 场景说明：根据首次启动 / 修改名称显示不同文字 */
    if (mode == NAME_INIT)
    {
        /* 首次启动游戏 */
        CenterText(out, view, top + 4, L"请输入玩家名称", NAME_C_TEXT);
        CenterText(out, view, top + 10,
                   L"ENTER 确认进入主菜单    ESC 退出游戏", NAME_C_HINT);
    }
    else
    {
        /* 修改玩家名称 */
        CenterText(out, view, top + 4, L"修改玩家名称", NAME_C_TEXT);
        CenterText(out, view, top + 10,
                   L"ENTER 确认修改    ESC 保留原名称返回主菜单", NAME_C_HINT);
    }

    /* 输入框：上边框 / 输入行 / 下边框 */
    DrawBoxLine(out, boxX, top + 6, fieldCols, NAME_C_BORDER);
    DrawBoxLine(out, boxX, top + 8, fieldCols, NAME_C_BORDER);

    /* 输入行两侧的竖边框 */
    {
        COORD p;
        DWORD w;
        p.X = (SHORT)boxX;
        p.Y = (SHORT)(top + 7);
        SetConsoleTextAttribute(out, NAME_C_BORDER);
        WriteConsoleOutputCharacterW(out, L"|", 1, p, &w);
        p.X = (SHORT)(boxX + fieldCols + 3);
        WriteConsoleOutputCharacterW(out, L"|", 1, p, &w);
    }

    /* 输入区先画成空白并显示光标 */
    RedrawField(out, fieldX, fieldY, fieldCols, buf, usedCols);
    RestoreConsoleCursor();          // 输入阶段显示光标，用户能看到插入点

    for (;;)
    {
        /* 读取失败时退出，防止持续读取失败造成死循环 */
        if (!ReadConsoleInputW(in, &rec, 1, &read) || read != 1)
        {
            result = 0;
            break;
        }

        if (rec.EventType != KEY_EVENT)          // 只看键盘事件
            continue;
        if (!rec.Event.KeyEvent.bKeyDown)        // 只看按下，松开事件忽略
            continue;

        ch = rec.Event.KeyEvent.uChar.UnicodeChar;

        /* 回车：输入结束；名称为空（全是空白字符）时不接受，继续等待输入 */
        if (ch == L'\r')
        {
            int valid = 0;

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

            if (valid)
            {
                /* 等待回车键松开，避免主菜单重复响应 */
                while (GetAsyncKeyState(VK_RETURN) & 0x8000)
                    Sleep(10);
                result = 1;
                break;
            }

            /* 名称为空，不退出，继续等待输入 */
            continue;
        }

        /* ESC：取消名称输入，返回 0；修改名称时调用方会保留原名称 */
        if (ch == L'\x1b')
        {
            /* 等待 ESC 松开，避免返回主菜单后误触退出 */
            while (GetAsyncKeyState(VK_ESCAPE) & 0x8000)
                Sleep(10);
            result = 0;
            break;
        }

        /* 退格：删掉最后一个字符 */
        if (ch == L'\b')
        {
            if (len > 0)
            {
                --len;
                usedCols -= CharCols(buf[len]);
                if (usedCols < 0)
                    usedCols = 0;
                buf[len] = L'\0';
                RedrawField(out, fieldX, fieldY, fieldCols, buf, usedCols);
            }
            continue;
        }

        /* 其他控制字符（Tab、方向键等）忽略 */
        if (ch < 0x20)
            continue;

        /* 忽略孤立代理项，避免半个字符写进输入框 */
        if (ch >= 0xD800 && ch <= 0xDFFF)
            continue;

        /*
         * 限制最大名称长度，同时保证显示宽度不超出输入框：
         * 超出时不再接收新字符
         */
        if (len >= maxLen - 1)
            continue;
        if (usedCols + CharCols(ch) > fieldCols)
            continue;

        buf[len++] = ch;
        buf[len] = L'\0';
        usedCols += CharCols(ch);

        /* 只重画输入区这一行，不整屏刷新 */
        RedrawField(out, fieldX, fieldY, fieldCols, buf, usedCols);
    }

cleanup:
    /* 完成输入或取消后隐藏光标、恢复原颜色和原输入模式 */
    HideCursor();
    if (haveColor)
        SetConsoleTextAttribute(out, oldColor);
    if (modeSaved)
        SetConsoleMode(in, oldMode);

    return result;
}
