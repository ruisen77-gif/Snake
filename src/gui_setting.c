#include "gui.h"
#include "gui_input.h"
#include "gui_render.h"
#include "gui_setting.h"
#include "rank.h"
#include "sound.h"
#include <wchar.h>

enum { LEFT_X=18, TOP_Y=60, CARD_W=180, CARD_H=158, GAP=8,
       SIDE=582, SIDE_W=240, BAR_Y=434, BAR_W=100, BAR_H=20,
       GO_Y=413, GO_H=51, SCALE=4 };
#define BG RGB(12,19,29)
#define PANEL RGB(23,34,48)
#define WHITE_INK RGB(236,242,249)
#define MUTED RGB(161,182,203)
#define GREEN_INK RGB(119,244,173)
#define GOLD_INK RGB(255,203,106)
static GameMap maps[MAP_COUNT];
static int cached;
static HFONT fonts[3];

typedef struct {
    int index,level;
    RankTable ranks;
    RankLoadResult result;
} Choices;

static void Load(Choices *s)
{
    RankInit(&s->ranks);
    s->result=RankLoad(&s->ranks,RankFileForMap(s->index));
}

static void Text(HDC dc,int x,int y,int w,int h,int size,UINT align,COLORREF color,const wchar_t *str)
{
    const int heights[]={16,18,22};
    if (!fonts[size])
        fonts[size]=CreateFontW(-heights[size],0,0,0,size==2?600:400,FALSE,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
            DEFAULT_PITCH|FF_DONTCARE,L"Microsoft YaHei");
    HGDIOBJ old=fonts[size]?SelectObject(dc,fonts[size]):NULL;
    RECT rect={x,y,x+w,y+h};
    SetTextColor(dc,color);
    DrawTextW(dc,str,-1,&rect,align|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    if (old && old!=HGDI_ERROR) SelectObject(dc,old);
}

static int CardX(int i) { return LEFT_X+(i%3)*(CARD_W+GAP); }
static int CardY(int i) { return TOP_Y+(i/3)*(CARD_H+GAP); }
static int BarX(int i) { return LEFT_X+i*(BAR_W+12); }

static void Card(HDC dc,int i,int selected)
{
    int x=CardX(i),y=CardY(i);
    const GameMap *m=&maps[i];
    COLORREF accent=selected?GREEN_INK:WHITE_INK;
    wchar_t label[48];
    GuiFillRect(dc,x,y,CARD_W,CARD_H,selected?GREEN_INK:RGB(61,81,101));
    GuiFillRect(dc,x+2,y+2,CARD_W-4,CARD_H-4,PANEL);
    swprintf(label,48,L"%02d  %ls",i+1,GetMapName(m->mode));
    Text(dc,x,y+3,CARD_W,32,1,DT_CENTER,accent,label);

    /* 40×20 个真实格直接映射到 160×80 像素，不做合并或采样。 */
    int ox=x+(CARD_W-MAP_WIDTH*SCALE)/2, oy=y+38;
    for (int row=0;row<MAP_HEIGHT;row++)
        for (int col=0;col<MAP_WIDTH;col++)
        {
            COLORREF c=((row+col)&1)?RGB(19,30,43):RGB(16,26,38);
            if (IsObstacle(m,col,row)) c=selected?GREEN_INK:RGB(170,184,199);
            GuiFillRect(dc,ox+col*SCALE,oy+row*SCALE,SCALE,SCALE,c);
        }
    Text(dc,x,y+120,CARD_W,32,0,DT_CENTER,selected?accent:MUTED,
         m->canWrap?L"允许穿墙":L"边界致命");
}

static void TopTen(HDC dc,const Choices *s)
{
    int x=SIDE,y=TOP_Y;
    GuiFillRect(dc,x,y,SIDE_W,2*CARD_H+GAP,PANEL);
    Text(dc,x,y+5,SIDE_W,28,1,DT_CENTER,GREEN_INK,L"当前地图 TOP 10");
    Text(dc,x,y+33,SIDE_W,25,0,DT_CENTER,GOLD_INK,GetMapName((MapMode)s->index));
    if (s->result==RANK_LOAD_ERROR || s->result==RANK_LOAD_CORRUPT)
    {
        Text(dc,x,y+120,SIDE_W,36,0,DT_CENTER,GOLD_INK,
            s->result==RANK_LOAD_CORRUPT?L"榜单文件损坏":L"榜单读取失败");
        return;
    }
    Text(dc,x+6,y+60,40,24,0,DT_CENTER,MUTED,L"排名");
    Text(dc,x+53,y+60,94,24,0,DT_LEFT,MUTED,L"玩家");
    Text(dc,x+147,y+60,81,24,0,DT_RIGHT,MUTED,L"分数");
    GuiFillRect(dc,x+10,y+86,SIDE_W-20,1,RGB(61,81,101));
    for (int i=0;i<RANK_MAX;i++)
    {
        int valid=i<s->ranks.valid_num, line=y+90+i*23;
        COLORREF color=RGB(107,129,149);
        if (valid) color=i==0?GOLD_INK:i==1?RGB(203,219,237):i==2?RGB(220,157,108):WHITE_INK;
        wchar_t n[16],points[24];
        swprintf(n,16,L"%02d",i+1);
        if (valid) swprintf(points,24,L"%d",s->ranks.data[i].score);
        Text(dc,x+6,line,40,23,0,DT_CENTER,color,n);
        Text(dc,x+53,line,90,23,0,DT_LEFT,color,valid?s->ranks.data[i].name:L"——");
        Text(dc,x+145,line,83,23,0,DT_RIGHT,color,valid?points:L"0");
    }
}

static void Draw(const Choices *s,const wchar_t *player)
{
    HDC dc=GuiBeginFrame(BG);
    if (!dc) return;
    int mode=SetBkMode(dc,TRANSPARENT);
    COLORREF old=GetTextColor(dc);
    wchar_t buf[80];
    Text(dc,18,9,130,40,2,DT_LEFT,WHITE_INK,L"游戏设置");
    swprintf(buf,80,L"当前玩家：%.40ls",player?player:L"");
    Text(dc,154,9,405,40,1,DT_LEFT,GREEN_INK,buf);
    Text(dc,SIDE,9,SIDE_W,40,0,DT_RIGHT,MUTED,
         SoundIsEnabled()?L"F5  音效：开启":L"F5  音效：关闭");
    for (int i=0;i<MAP_COUNT;i++) Card(dc,i,i==s->index);
    TopTen(dc,s);
    swprintf(buf,80,L"初始速度   %d 档",s->level);
    Text(dc,LEFT_X,393,225,34,1,DT_LEFT,WHITE_INK,buf);
    swprintf(buf,80,L"当前间隔：%d ms",SpeedFor(s->level,0));
    Text(dc,302,393,264,34,0,DT_RIGHT,MUTED,buf);
    for (int i=0;i<LEVEL_MAX;i++)
        GuiFillRect(dc,BarX(i),BAR_Y,BAR_W,BAR_H,i<s->level?GREEN_INK:RGB(46,64,83));
    GuiFillRect(dc,SIDE,GO_Y,SIDE_W,GO_H,GREEN_INK);
    Text(dc,SIDE,GO_Y,SIDE_W,GO_H,1,DT_CENTER,BG,L"开始游戏    Enter");
    GuiFillRect(dc,18,478,804,1,RGB(61,81,101));
    Text(dc,18,483,804,34,0,DT_CENTER,MUTED,
         L"WASD / 方向键 选地图      1–5 选档位      鼠标左键 选择      Enter 开始      Esc 返回");
    SetTextColor(dc,old);
    SetBkMode(dc,mode);
    GuiPresent();
}

static int Hit(const GuiEvent *e,int x,int y,int w,int h)
{
    return e->x>=x && e->x<x+w && e->y>=y && e->y<y+h;
}

/* 输入只修改临时选择，保留原游戏进度直至调用者确认。 */
enum { WAIT_INPUT, PLAY, BACK };
static int Handle(Choices *s,const GuiEvent *e)
{
    if (e->type==GUI_CLICK && e->button==MOUSE_LEFT_CLICK)
    {
        if (Hit(e,SIDE,GO_Y,SIDE_W,GO_H)) return PLAY;
        for (int i=0;i<MAP_COUNT;i++)
            if (Hit(e,CardX(i),CardY(i),CARD_W,CARD_H)) s->index=i;
        for (int i=0;i<LEVEL_MAX;i++)
            if (Hit(e,BarX(i),BAR_Y,BAR_W,BAR_H)) s->level=i+1;
    }
    if (e->type!=GUI_KEY) return WAIT_INPUT;
    if (e->key>=INPUT_LEVEL_1 && e->key<=INPUT_LEVEL_5)
        s->level=1+(int)e->key-INPUT_LEVEL_1;
    switch (e->key)
    {
        case INPUT_LEFT: s->index=(s->index+MAP_COUNT-1)%MAP_COUNT; break;
        case INPUT_RIGHT: s->index=(s->index+1)%MAP_COUNT; break;
        case INPUT_UP: s->index=(s->index+MAP_COUNT-3)%MAP_COUNT; break;
        case INPUT_DOWN: s->index=(s->index+3)%MAP_COUNT; break;
        case INPUT_CONFIRM: return PLAY;
        case INPUT_EXIT: return BACK;
        case INPUT_SOUND:
            SoundSetEnabled(!SoundIsEnabled());
            if (SoundIsEnabled()) SoundPlay(SOUND_CONFIRM);
            break;
        default: break;
    }
    return WAIT_INPUT;
}

int GuiChooseSettings(MapMode *map,int *level,const wchar_t *player)
{
    if (!map || !level) return 0;
    if (!cached)
    {
        for (int i=0;i<MAP_COUNT;i++) InitMap(&maps[i],(MapMode)i);
        cached=1;
    }
    Choices s={.index=CLASSIC,.level=DEFAULT_LEVEL};
    GuiInputClear();
    Load(&s);
    Draw(&s,player);
    int result=-1;
    while (GuiPumpMessages())
    {
        GuiEvent e;
        int dirty=0;
        while (GuiNextEvent(&e))
        {
            if (!GuiIsActive()) continue;
            int before=s.index, speed=s.level, sound=SoundIsEnabled();
            int action=Handle(&s,&e);
            if (action==BACK) {result=0;goto done;}
            if (action==PLAY)
            {
                *map=(MapMode)s.index;
                *level=s.level;
                SoundPlay(SOUND_CONFIRM);
                result=1;
                goto done;
            }
            if (before!=s.index) Load(&s);
            if (before!=s.index || speed!=s.level)
            {
                SoundPlay(SOUND_MENU_MOVE);
                dirty=1;
            }
            if (sound!=SoundIsEnabled()) dirty=1;
        }
        if (dirty) Draw(&s,player);
        Sleep(10);
    }
done:
    GuiInputClear();
    for (int i=0;i<3;i++)
    {
        if (fonts[i]) DeleteObject(fonts[i]);
        fonts[i]=NULL;
    }
    return result;
}
