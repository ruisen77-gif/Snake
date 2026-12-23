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
#include "setting.h"  // 游戏设置界面
#include "sound.h"    // 音效系统

/* ================= 游戏进度管理 ================= */

/*
 * 功能：判断是否存在可以继续的游戏
 *
 * 返回1：存在游戏进度
 * 返回0：不存在游戏进度
 */
static int HasSavedGame(const Game *game)
{
    return game != NULL &&
           game->snake.head != NULL &&
           game->state == STATE_PAUSED;
}

/*
 * 功能：释放当前游戏占用的内存
 * 并清空所有游戏进度
 */
static void ClearSavedGame(Game *game)
{
    if (game == NULL)
    {
        return;
    }

    /* 释放蛇身双向链表 */
    FreeSnake(&game->snake);

    /* 清空整个游戏结构体 */
    *game = (Game){0};

    /* 恢复为菜单状态 */
    game->state = STATE_MENU;
}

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

/*
 * 功能：处理F5音效开关
 *
 * 返回1：已经处理音效按键
 * 返回0：不是音效按键
 */
static int HandleSound(InputKey key)
{
    /* 判断是否按下F5 */
    if (key != INPUT_SOUND)
    {
        return 0;
    }

    /* 切换音效状态 */
    SoundSetEnabled(!SoundIsEnabled());

    /* 开启音效时播放确认音 */
    if (SoundIsEnabled())
    {
        SoundPlay(SOUND_CONFIRM);
    }

    return 1;
}

/*
 * 功能：显示主菜单并获取玩家选择
 */
static MenuState ChooseMenu(const wchar_t *playerName)
{
    MenuState selection;

    /* 初始化菜单 */
    MenuInit(&selection);

    /* 绘制主菜单 */
    MenuRender(selection, playerName);

    while (!MenuIsConfirmed())
    {
        Sleep(10);

        /* 保存原有选项 */
        MenuState old = selection;

        /* 获取键盘输入 */
        InputKey key = GetInput();

        /* 切换音效并刷新快捷键提示 */
        if (HandleSound(key))
        {
            MenuState unused;
        
            /* 清除菜单绘制缓存 */
            MenuInit(&unused);
        
            /* 保留当前选中的菜单项 */
            MenuRender(selection, playerName);
        
            continue;
        }

        /* 处理控制台缩放 */
        int zoom = HandleZoom(key);

        if (zoom || DisplayChanged())
        {
            MenuState unused;

            MenuInit(&unused);

            MenuRender(selection, playerName);

            continue;
        }

        /* 处理菜单输入 */
        MenuHandleInput(&selection, key);

        /* 菜单选项发生变化 */
        if (old != selection && !MenuIsConfirmed())
        {
            /* 播放菜单切换音效 */
            SoundPlay(SOUND_MENU_MOVE);

            /* 更新菜单显示 */
            MenuRender(selection, playerName);
        }

        /* 确认菜单选项 */
        if (MenuIsConfirmed() && key == INPUT_CONFIRM)
        {
            SoundPlay(SOUND_CONFIRM);
        }
    }

    /* 清除确认标记 */
    MenuClearConfirmed();

    return selection;
}

/*
 * 功能：选择地图类型和初始速度
 *
 * 返回1：确认开始游戏
 * 返回0：取消选择
 */
static int ChooseGameSettings(MapMode *mode, int *level,
                              const wchar_t *playerName)
{
    int mapIndex = CLASSIC;
    int selectedLevel = DEFAULT_LEVEL;

    /* 检查参数 */
    if (mode == NULL || level == NULL)
    {
        return 0;
    }

    /* 调用游戏设置界面，传入当前玩家名称 */
    SettingResult result = SettingRun(&mapIndex,
                                      &selectedLevel,
                                      playerName);

    /* 保持游戏控制台光标隐藏 */
    HideCursor();

    /* 玩家取消选择 */
    if (result != SETTING_CONFIRM)
    {
        return 0;
    }

    /* 检查地图编号是否合法 */
    if (mapIndex < 0 || mapIndex >= MAP_COUNT)
    {
        return 0;
    }

    /* 检查速度档位是否合法 */
    if (selectedLevel < LEVEL_MIN ||
        selectedLevel > LEVEL_MAX)
    {
        return 0;
    }

    /* 保存地图类型和初始速度 */
    *mode = (MapMode)mapIndex;
    *level = selectedLevel;

    /* 播放确认音效 */
    SoundPlay(SOUND_CONFIRM);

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

static void DrawFrame(
    const Game *game,
    const wchar_t *playerName)
{
    RenderGame(game, playerName);
    fflush(stdout);
}

/* 一次移动期间最多成功转向一次。暂停不会重置这个限制。 */
static void PlayRound(
    Game *game,
    int *turned,
    const wchar_t *playerName)
{
    /* 进入游戏时清除原有菜单 */
    ClearScreen();
    
    /* 记录当前窗口尺寸，避免首次循环重复刷新 */
    DisplayChanged();
    
    /* 绘制初始游戏画面 */
    DrawFrame(game, playerName);
    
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

        /* 获取键盘输入，同时维护按键状态 */
        InputKey key = GetInput();

        /* ================= 自动暂停 ================= */

        /* 判断游戏窗口是否失去焦点 */
        if (!IsGameWindowActive())
        {
            /* 只有正在运行的游戏才需要自动暂停 */
            if (game->state == STATE_PLAYING)
            {
                /* 切换到暂停状态 */
                game->state = STATE_PAUSED;
            
                /* 绘制暂停界面 */
                DrawFrame(game, playerName);
            }
        
            /* 重置蛇身移动计时 */
            lastMove = now;
        
            /* 跳过本次游戏更新 */
            continue;
        }

        /* 更新红色食物倒计时 */
        TickBonus(game, elapsed);

        /* F5切换音效 */
        HandleSound(key);

        int zoom = HandleZoom(key);
        if (DisplayChanged() || zoom)
        {
            ClearScreen();
            DrawFrame(game, playerName);
        }
        /* 按 ESC 保留游戏进度并返回主菜单 */
        if (key == INPUT_EXIT)
        {
            game->state = STATE_PAUSED;
            return;
        }
        /* 空格键暂停或恢复游戏 */
        if (key == INPUT_PAUSE)
        {
            /* 切换游戏状态 */
            PauseGame(game);
        
            /* 根据切换后的状态播放音效 */
            if (game->state == STATE_PAUSED)
            {
                SoundPlay(SOUND_PAUSE);
            }
            else if (game->state == STATE_PLAYING)
            {
                SoundPlay(SOUND_CONFIRM);
            }
        
            /* 更新游戏画面 */
            DrawFrame(game, playerName);
        
            /* 重置移动时间和倒计时时间基准 */
            lastMove = GetTickCount();
                    
            lastTick = lastMove;
                    
            continue;
        }

        if (game->state == STATE_PAUSED)
            continue;

        if (!*turned)
            *turned = HandleDirection(&game->snake, key);

        /* 到达蛇身移动时间 */
        if (GetTickCount() - lastMove >= (DWORD)game->speed)
        {
            /* 保存更新前的食物统计 */
            int oldEaten = game->eaten;
        
            int oldWhiteCount = game->whiteCount;
        
            /* 更新游戏逻辑 */
            UpdateGame(game);
        
            /* 移动完成后允许再次转向 */
            *turned = 0;
        
            /* 游戏仍然处于运行状态 */
            if (game->state == STATE_PLAYING)
            {
                /* 判断是否吃到食物 */
                if (game->eaten > oldEaten)
                {
                    /* 吃到普通食物 */
                    if (game->whiteCount > oldWhiteCount)
                    {
                        SoundPlay(SOUND_EAT);
                    }
                    else
                    {
                        /* 吃到红色特殊食物 */
                        SoundPlay(SOUND_EAT_RED);
                    }
                }
            
                /* 绘制游戏画面 */
                DrawFrame(game, playerName);
            }
        
            /* 更新时间 */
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

        /* F5 切换音效开关 */
        if (HandleSound(key))
        {
            RankRender(ranks, mode);
            continue;
        }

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
            /* 窗口尺寸变化或缩放时重新绘制 */
            if (HandleZoom(key) || DisplayChanged())
                RankRender(ranks, mode);

            continue;
        }

        /* 切换地图播放一次切换音效 */
        SoundPlay(SOUND_MENU_MOVE);

        /* 加载并显示切换后的排行榜 */
        RankLoad(ranks, RankFileForMap(mode));
        RankRender(ranks, mode);
    }
}


/*
 * 功能：确认是否放弃当前游戏进度
 *
 * 返回1：确认放弃
 * 返回0：取消操作
 */
static int ConfirmNewGame(void)
{
    const wchar_t *options[] =
    {
        L"取消",
        L"确认开始新游戏"
    };

    int result = ChooseSetting(
        L"开始新游戏将丢失当前进度",
        options,
        2,
        0
    );

    return result == 1;
}

/*
 * 功能：开始新游戏或继续原有游戏
 *
 * game：游戏对象
 * ranks：排行榜
 * playerName：玩家名称
 * resume：是否继续游戏
 * turned：本次移动前是否已经转向
 */
static void RunGame(Game *game, RankTable *ranks,
                    const wchar_t *playerName,
                    int resume, int *turned)
{
    MapMode mode;
    int level;

    /* ================= 继续游戏 ================= */

    if (resume)
    {
        /* 没有游戏进度 */
        if (!HasSavedGame(game))
        {
            return;
        }

        /* 恢复原有地图和难度 */
        mode = game->map.mode;
        level = game->difficulty;

        /* 恢复游戏运行状态 */
        game->state = STATE_PLAYING;
    }

    /* ================= 开始新游戏 ================= */

    else
    {
        /* 选择地图和难度 */
        /* 选择地图和初始速度 */
        if (!ChooseGameSettings(&mode, &level, playerName))
        {
            return;
        }

        /* 存在原有进度时进行确认 */
        if (HasSavedGame(game))
        {
            if (!ConfirmNewGame())
            {
                return;
            }
        }

        /* 清除旧游戏进度 */
        ClearSavedGame(game);

        /* 初始化新游戏 */
        InitGame(game, mode, level);

        *turned = 0;
    }

    /* ================= 游戏循环 ================= */

    while (game->snake.head != NULL)
    {
        /* 运行一局游戏 */
       PlayRound(game, turned, playerName);

        /* ESC 返回菜单，保留游戏进度 */
        if (game->state == STATE_PAUSED)
        {
            return;
        }

        /* 检查游戏结束状态 */
        if (game->state != STATE_GAMEOVER &&
            game->state != STATE_WIN)
        {
            break;
        }

        /* 根据游戏结束状态播放音效 */
        if (game->state == STATE_WIN)
        {
            SoundPlay(SOUND_WIN);
        }
        else
        {
            SoundPlay(SOUND_GAMEOVER);
        }

        /* 获取当前地图排行榜文件名 */
        const wchar_t *rankFile = RankFileForMap(mode);

        /* 加载最新排行榜 */
        RankLoadResult result = RankLoad(ranks, rankFile);

        /* 判断排行榜读取状态 */
        if (result == RANK_LOAD_OK ||
            result == RANK_LOAD_NOT_FOUND)
        {
            /* 添加本局成绩 */
            RankAdd(ranks, playerName, game->score);
        
            /* 保存排行榜 */
            if (!RankSave(ranks, rankFile))
            {
                MessageBoxW(
                    NULL,
                    L"排行榜保存失败！\n"
                    L"请检查文件权限或磁盘空间。\n"
                    L"本局成绩未保存。",
                    L"贪吃蛇 - 保存失败",
                    MB_OK | MB_ICONWARNING
                );
            }
        }
        else if (result == RANK_LOAD_CORRUPT)
        {
            MessageBoxW(
                NULL,
                L"检测到排行榜文件损坏！\n"
                L"为保护原有数据，已停止写入。\n"
                L"本局成绩未保存。",
                L"贪吃蛇 - 数据异常",
                MB_OK | MB_ICONWARNING
            );
        }
        else
        {
            MessageBoxW(
                NULL,
                L"无法读取排行榜文件！\n"
                L"请检查文件权限。\n"
                L"本局成绩未保存。",
                L"贪吃蛇 - 读取失败",
                MB_OK | MB_ICONWARNING
            );
        }
        
        /* 绘制游戏结束界面 */
        DrawFrame(game, playerName);

        /* ESC 返回主菜单 */
        if (WaitForChoice() == INPUT_EXIT)
        {
            break;
        }

        /* ENTER 重新开始 */
        ClearSavedGame(game);

        InitGame(game, mode, level);

        *turned = 0;
    }

    /* ================= 初始化失败处理 ================= */

    if (game->snake.head == NULL)
    {
        puts("Snake initialization failed. ENTER / ESC: Menu");

        WaitForChoice();
    }

    /* 游戏正常结束，释放内存 */
    ClearSavedGame(game);

    *turned = 0;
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

    /* 保存当前游戏进度 */
    Game game = {0};

    /* 保存本次移动的转向状态 */
    int turned = 0;

    /* 保存原控制台编码 */
    UINT oldPage = GetConsoleOutputCP();

    /* 设置UTF-8编码 */
    SetConsoleOutputCP(CP_UTF8);

    /* 初始化随机数种子 */
    srand((unsigned int)time(NULL));

    /* 初始化音效系统 */
    SoundInit();

    /* 隐藏光标 */
    HideCursor();

    /* 禁用快速编辑模式，防止鼠标点击卡死 */
    DisableQuickEdit();

    /* 保存本次程序运行期间的玩家名称 */
    wchar_t playerName[NAME_LEN] = {0};

    /*
     * 程序启动时输入一次玩家名称
     * 按ESC取消输入时退出程序
     */
    if (!ReadName(playerName, NAME_LEN, NAME_INIT))
    {
        /* 关闭音效系统 */
        SoundShutdown();
        
        /* 恢复控制台环境 */
        ClearScreen();
        RestoreDisplay();
        RestoreInputMode();
        RestoreConsoleCursor();

        /* 恢复原控制台编码 */
        if (oldPage != 0)
            SetConsoleOutputCP(oldPage);

        return 0;
    }

    /* ================= 主菜单循环 ================= */

    for (;;)
    {
        /* 更新继续游戏选项的可用状态 */
        MenuSetCanContinue(HasSavedGame(&game));

        MenuState choice = ChooseMenu(playerName);

        /* 退出游戏 */
        if (choice == MENU_EXIT)
        {
            break;
        }

        /* 开始新游戏 */
        if (choice == MENU_START)
        {
            RunGame(&game,
                    &ranks,
                    playerName,
                    0,
                    &turned);
        }

        /* 继续游戏 */
        else if (choice == MENU_CONTINUE)
        {
            RunGame(&game,
                    &ranks,
                    playerName,
                    1,
                    &turned);
        }

        /* 查看玩法说明 */
        else if (choice == MENU_HELP)
        {
            ShowHelp();
        }
        
        /* 查看排行榜 */
        else if (choice == MENU_RANK)
        {
            ShowRank(&ranks);
        }

        /* 修改玩家名称 */
        else if (choice == MENU_RENAME)
        {
            ChangePlayerName(playerName);
        }
    }

    /* 退出程序前释放游戏内存 */
    ClearSavedGame(&game);

    /* 关闭音效系统 */
    SoundShutdown();

    /* 清理并恢复控制台环境 */
    ClearScreen();
    RestoreDisplay();
    RestoreInputMode();
    RestoreConsoleCursor();

    /* 恢复原控制台编码 */
    if (oldPage != 0)
        SetConsoleOutputCP(oldPage);

    return 0;
}