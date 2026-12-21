#include "game.h"
#include "menu.h"
#include "render.h"
#include "rank.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>  // 提供 Sleep() 等 Windows API

#include "config.h"
#include "snake.h"
#include "food.h"
#include "console.h"
#include "input.h"  // 引入队友开发的键盘输入模块
#include "name.h"  // 玩家名称输入模块
#include "map.h"   // 地图模式定义

/*
 * 功能：处理玩家的方向输入
 *
 * 将输入模块的 InputKey 枚举转换成
 * 蛇身模块能够识别的移动方向。
 *
 * 返回1：成功改变方向
 * 返回0：方向没有发生变化
 */
static int HandleDirection(Snake *snake, InputKey key)
{
    /* 保存改变之前的方向 */
    int oldDirection = snake->direction;

    switch (key)
    {
        case INPUT_UP:
            ChangeDirection(snake, UP);
            break;

        case INPUT_DOWN:
            ChangeDirection(snake, DOWN);
            break;

        case INPUT_LEFT:
            ChangeDirection(snake, LEFT);
            break;

        case INPUT_RIGHT:
            ChangeDirection(snake, RIGHT);
            break;

        default:
            /* 非方向按键暂时不处理 */
            return 0;
    }

    /* 判断方向是否真正发生了改变 */
    return snake->direction != oldDirection;
}

/* 菜单只在选择改变时重绘。 */
static int HandleZoom(InputKey key)
{
    if (key == INPUT_ZOOM_IN) return ScaleDisplay(1);
    if (key == INPUT_ZOOM_OUT) return ScaleDisplay(-1);
    if (key == INPUT_AUTO) return ScaleDisplay(0);
    return 0;
}

/* 接收当前玩家名称并显示主菜单 */
static MenuState ChooseMenu(const wchar_t *playerName)
{
    MenuState selection;
    MenuInit(&selection);
    MenuRender(selection, playerName);
    DisplayChanged();
    while (!MenuIsConfirmed())
    {
        fflush(stdout);
        Sleep(10);
        MenuState old = selection;
        InputKey key = GetInput();
        int zoom = HandleZoom(key);
        if (DisplayChanged() || zoom)
        {
            MenuState unused;
            MenuInit(&unused); /* 清除菜单局部绘制缓存，保留当前选项 */
            MenuRender(selection, playerName);
            DisplayChanged();
            if (zoom) continue;
        }
        MenuHandleInput(&selection, key);
        if (old != selection && !MenuIsConfirmed())
            MenuRender(selection, playerName);
    }
    MenuClearConfirmed();
    return selection;
}

/*
 * 功能：选择地图类型和游戏难度
 *
 * mode：用于返回玩家选择的地图类型
 * level：用于返回玩家选择的难度等级
 *
 * 返回1：选择完成
 * 返回0：玩家取消选择
 */
static int ChooseGameSettings(MapMode *mode, int *level)
{
    /* 地图选项 */
    const wchar_t *maps[] = {
        L"经典模式",
        L"穿墙模式"
    };

    /* 难度选项 */
    const wchar_t *levels[] = {
        L"简单",
        L"较易",
        L"普通",
        L"困难",
        L"极难"
    };

    int mapIndex;
    int levelIndex;

    /* 选择地图和难度 */
    while (1)
    {
        /* 默认选择经典模式 */
        mapIndex = ChooseSetting(
            L"选择地图", maps, 2, 0
        );

        /* ESC返回主菜单 */
        if (mapIndex == -1)
            return 0;

        /* 默认选择普通难度 */
        levelIndex = ChooseSetting(
            L"选择难度", levels, 5, 2
        );

        /* ESC返回地图选择 */
        if (levelIndex == -1)
            continue;

        /* 选择完成 */
        break;
    }


    /* 将选项下标转换为地图枚举 */
    *mode = (MapMode)mapIndex;

    /* 数组下标从0开始，实际难度从1开始 */
    *level = levelIndex + 1;

    return 1;
}

static InputKey WaitForChoice(void)
{
    InputKey key;
    fflush(stdout);
    do {
        Sleep(10);
        key = GetInput();
    } while (key != INPUT_CONFIRM && key != INPUT_EXIT);
    return key;
}

static void DrawFrame(const Game *game)
{
    RenderGame(game);
    fflush(stdout);
}

/* 一次移动期间最多成功转向一次。暂停不会重置这个限制。 */
static void PlayRound(Game *game)
{
    int turned = 0;
    /* 进入游戏时清除原有菜单 */
    ClearScreen();
    
    /* 记录当前窗口尺寸，避免首次循环重复刷新 */
    DisplayChanged();
    
    /* 绘制初始游戏画面 */
    DrawFrame(game);
    
    /* 记录上一次移动时间 */
    DWORD lastMove = GetTickCount();
    /* 记录上一次更新红色食物倒计时的时间 */
    DWORD lastTick = lastMove;

    while (game->state == STATE_PLAYING || 
        game->state == STATE_PAUSED) {
        Sleep(10);

        /* 获取当前时间 */
        DWORD now = GetTickCount();

        /* 计算距离上一次循环经过的毫秒数 */
        DWORD elapsed = now - lastTick;

        /* 更新计时基准 */
        lastTick = now;

        /* 更新红色食物倒计时 */
        TickBonus(game, elapsed);

        InputKey key = GetInput();
        int zoom = HandleZoom(key);
        if (DisplayChanged() || zoom)
        {
            ClearScreen();
            DrawFrame(game);
        }
        if (key == INPUT_EXIT)
        {
            game->state = STATE_MENU;
            return;
        }
        if (key == INPUT_PAUSE)
        {
            PauseGame(game);
            DrawFrame(game);
            lastMove = GetTickCount();
            continue;
        }
        if (game->state == STATE_PAUSED)
            continue;

        if (!turned)
            turned = HandleDirection(&game->snake, key);

        if (GetTickCount() - lastMove >= (DWORD)game->speed)
        {
            UpdateGame(game);
            turned = 0;
            if (game->state == STATE_PLAYING)
                DrawFrame(game);
            lastMove = GetTickCount();
        }
    }
}

/* 查看排行榜 */
static void ShowRank(RankTable *ranks)
{
    /* 默认显示经典模式排行榜 */
    int mode = CLASSIC;

    /* 加载并显示排行榜 */
    RankLoad(ranks, RankFileForMap(mode));
    RankRender(ranks, mode);

    while (1)
    {
        Sleep(10);

        /* 获取键盘输入 */
        InputKey key = GetInput();

        /* Enter或ESC返回主菜单 */
        if (key == INPUT_CONFIRM || key == INPUT_EXIT)
            return;

        /* 上方向键：切换到上一张地图 */
        if (key == INPUT_UP)
        {
            mode = (mode + RANK_MAP_COUNT - 1)
                   % RANK_MAP_COUNT;
        }
        /* 下方向键：切换到下一张地图 */
        else if (key == INPUT_DOWN)
        {
            mode = (mode + 1) % RANK_MAP_COUNT;
        }
        else
        {
            /* 窗口尺寸变化时重新绘制 */
            if (HandleZoom(key) || DisplayChanged())
                RankRender(ranks, mode);

            continue;
        }

        /* 加载并显示切换后的排行榜 */
        RankLoad(ranks, RankFileForMap(mode));
        RankRender(ranks, mode);
    }
}

/* 每局只结算一次。当前地图没有障碍物，填满所有格子即获胜。 */
static void RunGame(RankTable *ranks, const wchar_t *playerName) {
    Game game = {0};

    MapMode mode;
    int level;

    if (!ChooseGameSettings(&mode, &level))
        return;

    /* 加载当前地图对应的排行榜 */
    RankLoad(ranks, RankFileForMap(mode));

    /* 初始化游戏 */
    InitGame(&game, mode, level);

    while (game.snake.head != NULL)
    {
        PlayRound(&game);
        if (game.state != STATE_GAMEOVER &&
        game.state != STATE_WIN)
            break;
        
        /* 将本局成绩加入排行榜 */
        RankAdd(ranks, playerName, game.score);

        /* 保存到当前地图对应的排行榜文件 */
        RankSave(ranks, RankFileForMap(mode));
        
        /* 绘制游戏结算界面 */
        DrawFrame(&game);

        /* ESC返回主菜单，Enter重新开始 */
        if (WaitForChoice() == INPUT_EXIT)
            break;

        /* 释放上一局的蛇身链表 */
        FreeSnake(&game.snake);

        /* 保留原来的地图和难度，重新初始化 */
        InitGame(&game, mode, level);

    }
    if (game.snake.head == NULL)
    {
        puts("Snake initialization failed. ENTER / ESC: Menu");
        WaitForChoice();
    }
    FreeSnake(&game.snake);
}

/* 仅尝试一次。使用系统目录和宽字符路径，兼容中文及空格。 */
static int StartConsoleHost(void)
{
    wchar_t host[MAX_PATH], exe[32768], command[32768];
    UINT n = GetSystemDirectoryW(host, MAX_PATH);
    if (!n || n + wcslen(L"\\conhost.exe") >= MAX_PATH)
        return 0;
    wcscat(host, L"\\conhost.exe");
    DWORD length = GetModuleFileNameW(NULL, exe, 32768);
    if (!length || length >= 32768)
        return 0;
    int count = swprintf(command, 32768, L"\"%ls\" \"%ls\" --snake-hosted", host, exe);
    if (count < 0 || count >= 32768)
        return 0;

    STARTUPINFOW startup = {0};
    PROCESS_INFORMATION process = {0};
    startup.cb = sizeof startup;
    if (!CreateProcessW(host, command, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
                        NULL, NULL, &startup, &process))
        return 0;
    CloseHandle(process.hThread);
    /* 宿主立即退出时保留原窗口，避免游戏无法启动。 */
    DWORD result = WaitForSingleObject(process.hProcess, 500);
    CloseHandle(process.hProcess);
    return result != WAIT_OBJECT_0;
}

/*
 * 功能：修改当前玩家名称
 * 按Enter确认修改，按ESC取消修改
 */
static void ChangePlayerName(wchar_t *playerName)
{
    /* 使用临时数组保存新名称，避免覆盖原名称 */
    wchar_t newName[NAME_LEN] = {0};

    /* 调用已有的名称输入函数 */
    if (ReadName(newName, NAME_LEN, NAME_CHANGE))
    {
        /* 确认输入成功后，将新名称复制到原数组 */
        wcscpy(playerName, newName);
    }

    /* 如果按ESC取消，原来的玩家名称保持不变 */
}

int main(int argc, char **argv)
{
    /* 判断是否已经通过传统控制台启动 */
    int hosted = argc > 1 &&
                 strcmp(argv[1], "--snake-hosted") == 0;

    /* 初始化显示环境 */
    if (!InitDisplay() && !hosted && StartConsoleHost())
        return 0;

    /* 初始化排行榜 */
    RankTable ranks = {0};

    /* 保存原控制台编码 */
    UINT oldPage = GetConsoleOutputCP();

    /* 设置UTF-8编码 */
    SetConsoleOutputCP(CP_UTF8);

    /* 初始化随机数种子 */
    srand((unsigned int)time(NULL));

    /* 隐藏光标 */
    HideCursor();

    /* 保存本次程序运行期间的玩家名称 */
    wchar_t playerName[NAME_LEN] = {0};

    /*
     * 程序启动时输入一次玩家名称
     * 按ESC取消输入时退出程序
     */
    if (!ReadName(playerName, NAME_LEN, NAME_INIT))
    {
        /* 恢复控制台环境 */
        ClearScreen();
        RestoreDisplay();
        RestoreConsoleCursor();

        /* 恢复原控制台编码 */
        if (oldPage != 0)
            SetConsoleOutputCP(oldPage);

        return 0;
    }

    /* 主菜单循环 */
    for (;;)
    {
        /* 将当前玩家名称传递给主菜单 */
        MenuState choice = ChooseMenu(playerName);

        /* 退出游戏 */
        if (choice == MENU_EXIT)
            break;

        /* 开始游戏 */
        if (choice == MENU_START)
        {
            RunGame(&ranks, playerName);
        }

        /* 查看排行榜 */
        else if (choice == MENU_RANK)
        {
            ShowRank(&ranks);
        }

        /* 修改当前玩家名称 */
        else if (choice == MENU_RENAME) {
            ChangePlayerName(playerName);
        }
    }

    /* 清理并恢复控制台环境 */
    ClearScreen();
    RestoreDisplay();
    RestoreConsoleCursor();

    /* 恢复原控制台编码 */
    if (oldPage != 0)
        SetConsoleOutputCP(oldPage);

    return 0;
}