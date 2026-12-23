#include "gui.h"
#include "gui_pages.h"
#include "gui_menu.h"
#include "gui_name.h"
#include "gui_setting.h"
#include "rank.h"
#include "gui_render.h"
#include "gui_round.h"
#include "sound.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <wchar.h>

/* 新局初始化成功后再释放旧蛇，取消确认不会丢进度。 */
static int Start(Game *game,GuiRound *round,MapMode map,int level)
{
    Game next={0};
    InitGame(&next,map,level);
    if (!next.snake.head)
    {
        MessageBoxW(GuiWindow(),L"游戏初始化失败",L"Snake",MB_OK|MB_ICONERROR);
        return 0;
    }
    if (game->snake.head) FreeSnake(&game->snake);
    *game=next;
    GuiRoundStart(round,GetTickCount());
    return 1;
}

int WINAPI WinMain(HINSTANCE app,HINSTANCE prev,LPSTR cmd,int show)
{
    (void)app; (void)prev; (void)show;
    (void)cmd;
    if (!GuiInit(L"Snake Evolution",GUI_GAME_W,GUI_GAME_H)) return 1;
    GuiInputInit();
    SoundInit();
    srand((unsigned)time(NULL));
    Game game={0};
    GuiRound round={0};
    MenuState selection=MENU_START;
    int running=1,menu=1,dirty=1;
    /* 当前玩家名称，允许在主菜单修改 */
    wchar_t name[NAME_LEN] = {0};

    /* 本局玩家名称，开局后保持不变 */
    wchar_t roundName[NAME_LEN] = {0};
    int login=GuiReadName(name,NAME_LEN,NAME_INIT);
    if (login!=1) running=0;
    else SoundPlay(SOUND_CONFIRM);
    while (running && GuiPumpMessages())
    {
        int saved=game.snake.head && game.state==STATE_PAUSED;
        if (menu || game.state==STATE_GAMEOVER || game.state==STATE_WIN)
        {
            GuiEvent e;
            while (GuiNextEvent(&e))
            {
                if (!GuiIsActive() || e.type==GUI_FOCUS_LOST) continue;
                dirty=1;
                if (!menu)
                {
                    if (e.type!=GUI_KEY) continue;
                    if (e.key==INPUT_EXIT) { menu=1; selection=MENU_START; }
                    else if (e.key == INPUT_CONFIRM)
                    {
                        /* 保留原地图和初始档位，重新开始游戏 */
                        if (Start(&game, &round,
                                  game.map.mode, game.difficulty))
                        {
                            wcscpy(roundName, name);
                        }
                    }
                    else continue;
                }
                else
                {
                    if (!GuiMenuHandle(&selection,saved,&e)) continue;
                    SoundPlay(SOUND_CONFIRM);
                    if (selection==MENU_EXIT) running=0;
                    else if (selection==MENU_CONTINUE && saved)
                    {
                        GuiRoundResume(&round,&game,GetTickCount());
                        menu=0;
                    }
                    else if (selection==MENU_START)
                    {
                        MapMode chosen=CLASSIC;
                        int level=DEFAULT_LEVEL;
                        
                        int action=GuiChooseSettings(&chosen,&level,name);
                        
                        
                        if (action<0) running=0;
                        else if (action==1 && (!saved ||
                            MessageBoxW(GuiWindow(),
                            L"开始新游戏会清除当前进度，确定继续吗？",
                            L"Snake Evolution",
                            MB_YESNO|MB_ICONQUESTION|
                            MB_DEFBUTTON2)==IDYES))
                        {
                            menu = !Start(&game, &round, chosen, level);
                                                    
                            /* 新游戏初始化成功后，锁定本局玩家名称 */
                            if (!menu)
                            {
                                wcscpy(roundName, name);
                            }
                        }
                    }
                    else if (selection==MENU_RENAME)
                    {
                        int result=GuiReadName(name,NAME_LEN,NAME_CHANGE);
                        if (result<0) running=0;
                        else if (result==1) SoundPlay(SOUND_CONFIRM);
                    }
                    else if (selection==MENU_HELP) running=GuiShowHelp();
                    else if (selection==MENU_RANK) running=GuiShowRanks();
                }
                GuiInputClear();
                break;
            }
        }
        else
        {
            RoundAction a=GuiRoundStep(&round,&game,GetTickCount(),GuiIsActive());
            /* 只在状态切换的这一帧记分，面板重绘、返回、重试均不再写入。 */
            if (a==ROUND_FINISHED)
            {
                const wchar_t *warning =
                GuiRecordResult(&game, roundName);
                if (warning)
                {
                    GuiRenderGame(&game, roundName);
                    MessageBoxW(GuiWindow(),warning,L"排行榜",MB_OK|MB_ICONWARNING);
                    GuiInputClear();
                }
            }
            if (a==ROUND_MENU) { menu=1; selection=MENU_CONTINUE; }
            if (a!=ROUND_IDLE) dirty=1;
        }
        if (running && dirty)
        {
            if (menu) GuiMenuDraw(selection,game.snake.head && game.state==STATE_PAUSED,name);
            else GuiRenderGame(&game, roundName);
            dirty=0;
        }
        Sleep(10);
    }
    if (game.snake.head) FreeSnake(&game.snake);
    GuiMenuShutdown();
    GuiRenderShutdown();
    SoundShutdown();
    GuiShutdown();
    return 0;
}
