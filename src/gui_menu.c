#include "gui.h"
#include "gui_menu.h"
#include "gui_render.h"
#include "sound.h"

enum { CX=GUI_GAME_W/2, TOP=140, STEP=46, HALF=156 };
static HFONT fonts[3];

static void Text(HDC dc,int x,int y,int width,int height,int size,COLORREF color,const wchar_t *s)
{
    static const int sizes[]={17,23,36};
    if (!fonts[size])
        fonts[size]=CreateFontW(-sizes[size],0,0,0,size==2?700:400,FALSE,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
            DEFAULT_PITCH|FF_DONTCARE,L"Microsoft YaHei");
    HGDIOBJ old=fonts[size]?SelectObject(dc,fonts[size]):NULL;
    RECT r={x,y,x+width,y+height};
    SetTextColor(dc,color);
    DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    if (old && old!=HGDI_ERROR) SelectObject(dc,old);
}

void GuiMenuShutdown(void)
{
    for (int i=0;i<3;i++)
    {
        if (fonts[i]) DeleteObject(fonts[i]);
        fonts[i]=NULL;
    }
}

void GuiMenuDraw(MenuState selection,int saved,const wchar_t *name)
{
    const wchar_t *items[MENU_COUNT]={L"开始游戏",L"继续游戏",
        L"玩法说明",L"查看排行榜",L"修改名称",L"退出游戏"};
    const COLORREF accent=RGB(119,244,173), white=RGB(235,240,245);
    HDC dc=GuiBeginFrame(RGB(12,19,29));
    if (!dc) return;
    COLORREF old=GetTextColor(dc);
    int mode=SetBkMode(dc,TRANSPARENT);
    wchar_t player[80];
    swprintf(player,80,L"当前玩家：%.48ls",name && *name?name:L"未命名");
    GuiFillRect(dc,CX-270,28,540,1,RGB(75,117,134));
    Text(dc,0,34,GUI_GAME_W,54,2,white,L"SNAKE EVOLUTION");
    GuiFillRect(dc,CX-270,92,540,1,RGB(75,117,134));
    Text(dc,CX-260,96,520,38,0,accent,player);
    for (int i=0;i<MENU_COUNT;i++)
    {
        int y=TOP+i*STEP;
        int selected=(int)selection==i;
        int disabled=i==MENU_CONTINUE && !saved;
        if (selected && !disabled)
        {
            GuiFillRect(dc,CX-HALF,y,2*HALF,STEP-4,RGB(23,42,52));
            Text(dc,CX-HALF+12,y,36,STEP-4,1,accent,L">");
        }
        Text(dc,CX-110,y,220,STEP-4,1,disabled?RGB(109,126,143):selected?accent:white,items[i]);
    }
    GuiFillRect(dc,CX-270,430,540,1,RGB(75,117,134));
    Text(dc,0,440,GUI_GAME_W,30,0,white,L"↑ ↓ 选择     Enter 确认     鼠标左键选择     Esc 退出");
    Text(dc,0,472,GUI_GAME_W,28,0,accent,SoundIsEnabled()?L"F2 缩小    F3 放大    F4 自动缩放    F5 音效：开启":L"F2 缩小    F3 放大    F4 自动缩放    F5 音效：关闭");
    SetTextColor(dc,old);
    SetBkMode(dc,mode);
    GuiPresent();
}

int GuiMenuHandle(MenuState *selection,int saved,const GuiEvent *e)
{
    if (!saved && *selection==MENU_CONTINUE) *selection=MENU_START;
    if (e->type==GUI_CLICK)
    {
        if (e->button!=MOUSE_LEFT_CLICK || e->x<CX-HALF || e->x>=CX+HALF ||
            e->y<TOP || e->y>=TOP+MENU_COUNT*STEP || (e->y-TOP)%STEP>=STEP-4) return 0;
        int i=(e->y-TOP)/STEP;
        if (i==MENU_CONTINUE && !saved) return 0;
        *selection=(MenuState)i;
        return 1;
    }
    if (e->type!=GUI_KEY) return 0;
    if (e->key==INPUT_EXIT) { *selection=MENU_EXIT; return 1; }
    if (e->key==INPUT_CONFIRM) return 1;
    if (e->key==INPUT_UP || e->key==INPUT_DOWN)
    {
        int delta=e->key==INPUT_UP?MENU_COUNT-1:1;
        do { *selection=(MenuState)(((int)*selection+delta)%MENU_COUNT); }
        while (!saved && *selection==MENU_CONTINUE);
        SoundPlay(SOUND_MENU_MOVE);
    }
    if (e->key==INPUT_SOUND)
    {
        SoundSetEnabled(!SoundIsEnabled());
        if (SoundIsEnabled()) SoundPlay(SOUND_CONFIRM);
    }
    return 0;
}
