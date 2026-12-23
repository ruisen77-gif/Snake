#include "gui_pages.h"
#include "gui.h"
#include "gui_input.h"
#include "gui_render.h"
#include "rank.h"
#include "sound.h"
#include <wchar.h>

#define PAPER RGB(12,19,29)
#define CARD RGB(23,34,48)
#define INK RGB(235,240,245)
#define DIM RGB(161,182,203)
#define ACCENT RGB(119,244,173)
#define GOLD RGB(255,203,106)
#define CORAL RGB(255,110,120)
static HFONT fonts[3];

const wchar_t *GuiRecordResult(const Game *g,
                               const wchar_t *player)
{
    /* 只允许已经结束的对局记录成绩 */
    if (!g || (g->state != STATE_WIN &&
               g->state != STATE_GAMEOVER))
    {
        return NULL;
    }

    /* 零分及负分不参与排行榜 */
    if (g->score <= 0)
    {
        return NULL;
    }

    /* 检查玩家名称 */
    if (!player || !*player)
    {
        return L"玩家名称为空，本局未保存。";
    }

    /* 获取当前地图对应的排行榜文件 */
    const wchar_t *path = RankFileForMap(g->map.mode);

    if (!path)
    {
        return L"地图编号无效，本局未保存。";
    }

    /* 加载已有排行榜 */
    RankTable table = {0};
    RankLoadResult status = RankLoad(&table, path);

    if (status == RANK_LOAD_CORRUPT)
    {
        return L"当前地图排行榜已损坏。已保留原文件，本局未保存。";
    }

    if (status != RANK_LOAD_OK &&
        status != RANK_LOAD_NOT_FOUND)
    {
        return L"当前地图排行榜读取失败，本局未保存。";
    }

    /* 排行榜已满且没有超过最后一名 */
    if (table.valid_num == RANK_MAX &&
        g->score <= table.data[RANK_MAX - 1].score)
    {
        return NULL;
    }

    /* 添加成绩并保存 */
    RankAdd(&table, player, g->score);

    if (!RankSave(&table, path))
    {
        return L"成绩写入失败，请检查文件权限和磁盘空间。";
    }

    return NULL;
}
static void Label(HDC dc,int x,int y,int w,int h,int style,UINT align,COLORREF color,const wchar_t *s)
{
    const int heights[]={16,19,26};
    if (!fonts[style])
        fonts[style]=CreateFontW(-heights[style],0,0,0,style?600:400,FALSE,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Microsoft YaHei");
    HGDIOBJ old=fonts[style]?SelectObject(dc,fonts[style]):NULL;
    RECT box={x,y,x+w,y+h};
    SetTextColor(dc,color);
    DrawTextW(dc,s,-1,&box,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    if (old && old!=HGDI_ERROR) SelectObject(dc,old);
}

static void Help(HDC dc)
{
    static const wchar_t *head[]={L"基本操作",L"食物规则",L"地图规则"};
    static const wchar_t *line[][3]={
        {L"WASD / 方向键控制移动，不能直接掉头。",L"空格暂停或继续。切出游戏后自动暂停，按空格恢复。",
         L"Esc 返回主菜单并保留本局进度。设置页按 1–5 选择初始档位。"},
        {L"白色食物加 10 分，蛇身增长一格。每吃 3 个白食，有机会生成红食。",
         L"红色食物限时 8 秒，奖励 20–100 分，越早吃分数越高。",
         L"每吃一个食物，移动间隔缩短 10 毫秒，最短 60 毫秒。"},
        {L"方寸围城碰到边界即失败，其余五张地图允许穿墙。",
         L"撞上灰色障碍物或自己的身体会失败。占满全部可用格子即可获胜。",
         L"结算后按 Enter 重玩当前地图，按 Esc 返回主菜单。"}
    };
    for (int i=0;i<3;i++)
    {
        int y=66+131*i;
        GuiFillRect(dc,52,y,736,122,CARD);
        Label(dc,74,y+4,690,30,1,DT_LEFT,ACCENT,head[i]);
        for (int j=0;j<3;j++)
            Label(dc,74,y+34+27*j,690,27,0,DT_LEFT,
                  i==1 && j==1 ? CORAL:INK,line[i][j]);
    }
}

static void Ranks(HDC dc,int map)
{
    RankTable table={0};
    RankLoadResult status=RankLoad(&table,RankFileForMap(map));
    for (int i=0;i<MAP_COUNT;i++)
    {
        int x=36+129*i;
        GuiFillRect(dc,x,64,123,36,i==map?ACCENT:CARD);
        Label(dc,x,64,123,36,0,DT_CENTER,i==map?PAPER:INK,GetMapName((MapMode)i));
    }
    GuiFillRect(dc,82,114,676,338,CARD);
    Label(dc,100,116,85,32,0,DT_CENTER,DIM,L"排名");
    Label(dc,207,116,366,32,0,DT_LEFT,DIM,L"玩家");
    Label(dc,582,116,146,32,0,DT_RIGHT,DIM,L"分数");
    if (status!=RANK_LOAD_OK && status!=RANK_LOAD_NOT_FOUND)
    {
        Label(dc,82,240,676,38,1,DT_CENTER,CORAL,
              status==RANK_LOAD_CORRUPT?L"榜单文件损坏，已保留原文件":L"排行榜读取失败");
        return;
    }
    for (int i=0;i<RANK_MAX;i++)
    {
        int y=149+30*i,valid=i<table.valid_num;
        COLORREF c=valid?(i==0?GOLD:i==1?RGB(203,219,237):i==2?RGB(220,157,108):INK):RGB(113,133,155);
        wchar_t num[16],score[24];
        swprintf(num,16,L"%02d",i+1);
        if (valid) swprintf(score,24,L"%d",table.data[i].score);
        Label(dc,100,y,85,29,0,DT_CENTER,c,num);
        Label(dc,207,y,366,29,0,DT_LEFT,c,valid?table.data[i].name:L"——");
        Label(dc,582,y,146,29,0,DT_RIGHT,c,valid?score:L"0");
    }
}

static void DrawPage(int ranks,int map)
{
    HDC dc=GuiBeginFrame(PAPER);
    if (!dc) return;
    int mode=SetBkMode(dc,TRANSPARENT);
    COLORREF old=GetTextColor(dc);
    Label(dc,140,10,560,44,2,DT_CENTER,INK,ranks?L"地图排行榜  /  TOP 10":L"玩法说明  /  HOW TO PLAY");
    Label(dc,700,15,120,34,0,DT_RIGHT,ACCENT,SoundIsEnabled()?L"F5 音效：开":L"F5 音效：关");
    if (ranks) Ranks(dc,map); else Help(dc);
    Label(dc,38,467,590,38,0,DT_LEFT,DIM,
          ranks?L"方向键或点击地图切换     Enter / Esc 返回":L"F2 缩小   F3 放大   F4 自动缩放     Enter / Esc 返回");
    GuiFillRect(dc,656,466,144,38,CARD);
    Label(dc,656,466,144,38,0,DT_CENTER,ACCENT,L"返回主菜单");
    SetTextColor(dc,old);
    SetBkMode(dc,mode);
    GuiPresent();
}

static int Show(int ranks)
{
    int map=CLASSIC,dirty=1,result=0;
    GuiInputClear();
    while (GuiPumpMessages())
    {
        if (dirty) { DrawPage(ranks,map); dirty=0; }
        GuiEvent e;
        while (GuiNextEvent(&e))
        {
            if (!GuiIsActive()) continue;
            int prev=map;
            if (e.type==GUI_KEY)
            {
                if (e.key==INPUT_CONFIRM || e.key==INPUT_EXIT) { result=1; goto done; }
                if (e.key==INPUT_SOUND)
                {
                    SoundSetEnabled(!SoundIsEnabled());
                    if (SoundIsEnabled()) SoundPlay(SOUND_CONFIRM);
                    dirty=1;
                }
                if (ranks && (e.key==INPUT_UP || e.key==INPUT_LEFT)) map=(map+MAP_COUNT-1)%MAP_COUNT;
                if (ranks && (e.key==INPUT_DOWN || e.key==INPUT_RIGHT)) map=(map+1)%MAP_COUNT;
            }
            if (e.type==GUI_CLICK && e.button==MOUSE_LEFT_CLICK)
            {
                if (e.x>=656 && e.x<800 && e.y>=466 && e.y<504) { result=1; goto done; }
                if (ranks && e.y>=64 && e.y<100)
                    for (int i=0;i<MAP_COUNT;i++)
                        if (e.x>=36+129*i && e.x<159+129*i) map=i;
            }
            if (prev!=map) { SoundPlay(SOUND_MENU_MOVE); dirty=1; }
        }
        Sleep(10);
    }
done:
    for (int i=0;i<3;i++) { if (fonts[i]) DeleteObject(fonts[i]); fonts[i]=NULL; }
    GuiInputClear();
    return result;
}

int GuiShowHelp(void) { return Show(0); }
int GuiShowRanks(void) { return Show(1); }
