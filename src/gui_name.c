#include "gui.h"
#include "gui_name.h"
#include "gui_input.h"
#include "gui_render.h"
#include "rank.h"
#include <wchar.h>

/* 单窗口、单线程。编辑期间使用系统 EDIT 控件接收输入法和粘贴。 */
static WNDPROC previous;
static int action,composing;

static LRESULT CALLBACK NameProc(HWND h,UINT msg,WPARAM wp,LPARAM lp)
{
    if (msg==WM_IME_STARTCOMPOSITION) composing=1;
    if (msg==WM_IME_ENDCOMPOSITION || msg==WM_KILLFOCUS) composing=0;
    if (msg==WM_KEYDOWN && !composing && (wp==VK_RETURN || wp==VK_ESCAPE))
    {
        if (!(lp & (1L<<30)) && !action) action=(wp==VK_RETURN)?1:-1;
        return 0;
    }
    if (msg==WM_CHAR && !composing && (wp==VK_RETURN || wp==VK_ESCAPE)) return 0;
    return CallWindowProcW(previous,h,msg,wp,lp);
}

static int ValidName(const wchar_t *s,int capacity)
{
    int visible=0;
    if (!s || capacity<2) return 0;
    for (int i=0;s[i];++i)
    {
        unsigned c=(unsigned)s[i];
        if (i>=capacity-1 || c<32 || c==127 || (c>=0xd800 && c<=0xdfff)
            || c>0xffff) return 0;
        if (c!=32 && c!=0x3000 && c!=0xa0 && !(c>=0x2000 && c<=0x200b))
            visible=1;
    }
    return visible;
}

static void Line(HDC dc,int y,const wchar_t *text,COLORREF color)
{
    RECT rc={0,y,GUI_GAME_W,y+38};
    SetTextColor(dc,color);
    DrawTextW(dc,text,-1,&rc,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
}

static void NameScreen(NameMode mode,HFONT font,int invalid,int limit)
{
    HDC dc=GuiBeginFrame(RGB(12,19,29));
    if (!dc) return;
    HGDIOBJ old=font?SelectObject(dc,font):NULL;
    COLORREF saved=GetTextColor(dc);
    COLORREF green=RGB(119,244,173);
    int cx=GUI_GAME_W/2;
    GuiFillRect(dc,cx-260,96,520,1,green);
    Line(dc,106,L"SNAKE EVOLUTION",green);
    GuiFillRect(dc,cx-260,154,520,1,green);
    Line(dc,182,mode==NAME_INIT?L"请输入玩家名称":L"修改玩家名称",RGB(235,240,245));
    GuiFillRect(dc,cx-202,237,404,46,green);
    wchar_t hint[64];
    swprintf(hint,64,L"支持中文、英文和数字，最多 %d 个字符",limit);
    Line(dc,298,invalid?L"请输入有效名称，不能只含空格或包含表情符号":hint,
         invalid?RGB(255,110,110):RGB(161,182,203));
    Line(dc,362,mode==NAME_INIT?L"Enter 确认进入主菜单     Esc 退出游戏":
        L"Enter 确认修改     Esc 保留原名称返回主菜单",RGB(249,241,165));
    SetTextColor(dc,saved);
    if (old && old!=HGDI_ERROR) SelectObject(dc,old);
    GuiPresent();
}

/* EDIT 是真正的子窗口，不能靠父窗口的 StretchBlt 缩放。 */
static void LayoutEdit(HWND edit,HFONT *owned,int *lastW,int *lastH)
{
    RECT rc;
    if (!GetClientRect(GuiWindow(),&rc) || rc.right<=0 || rc.bottom<=0) return;
    if (*lastW==rc.right && *lastH==rc.bottom) return;
    *lastW=rc.right;
    *lastH=rc.bottom;
    int x=MulDiv(GUI_GAME_W/2-200,rc.right,GUI_GAME_W);
    int y=MulDiv(239,rc.bottom,GUI_GAME_H);
    int w=MulDiv(400,rc.right,GUI_GAME_W);
    int h=MulDiv(42,rc.bottom,GUI_GAME_H);
    HFONT f=CreateFontW(-MulDiv(21,rc.bottom,GUI_GAME_H),0,0,0,400,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
        DEFAULT_PITCH|FF_DONTCARE,L"Microsoft YaHei");
    if (f)
    {
        SendMessageW(edit,WM_SETFONT,(WPARAM)f,FALSE);
        if (*owned) DeleteObject(*owned);
        *owned=f;
    }
    MoveWindow(edit,x,y,w,h,TRUE);
    InvalidateRect(GuiWindow(),NULL,FALSE);
    InvalidateRect(edit,NULL,TRUE);
}

int GuiReadName(wchar_t *name,int capacity,NameMode mode)
{
    HWND owner=GuiWindow();
    if (!owner || !name || capacity<2 || capacity>NAME_LEN) return -1;
    action=composing=0;
    GuiInputClear();
    HFONT font=CreateFontW(-21,0,0,0,400,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
            DEFAULT_PITCH|FF_DONTCARE,L"Microsoft YaHei");
    NameScreen(mode,font,0,capacity-1);
    HFONT editFont=NULL;
    int lastW=0,lastH=0;
    HWND edit=CreateWindowExW(0,L"EDIT",mode==NAME_CHANGE?name:L"",
        WS_CHILD|WS_VISIBLE|ES_CENTER|ES_AUTOHSCROLL,
        GUI_GAME_W/2-200,239,400,42,owner,NULL,GetModuleHandleW(NULL),NULL);
    int result=-1;
    if (!edit) goto failed;
    previous=(WNDPROC)SetWindowLongPtrW(edit,GWLP_WNDPROC,(LONG_PTR)NameProc);
    if (!previous) goto failed;
    LayoutEdit(edit,&editFont,&lastW,&lastH);
    SendMessageW(edit,EM_SETLIMITTEXT,(WPARAM)(capacity-1),0);
    SendMessageW(edit,EM_SETSEL,0,-1);
    SetFocus(edit);
    while (GuiPumpMessages())
    {
        LayoutEdit(edit,&editFont,&lastW,&lastH);
        if (GuiIsActive() && GetFocus()!=edit) SetFocus(edit);
        if (action<0) { result=0; break; }
        if (action>0)
        {
            wchar_t draft[NAME_LEN]={0};
            action=0;
            GetWindowTextW(edit,draft,capacity);
            if (ValidName(draft,capacity))
            {
                wcscpy(name,draft);
                result=1;
                break;
            }
            NameScreen(mode,font,1,capacity-1);
            InvalidateRect(edit,NULL,TRUE);
            SendMessageW(edit,EM_SETSEL,0,-1);
        }
        Sleep(10);
    }
    if (IsWindow(edit)) SetWindowLongPtrW(edit,GWLP_WNDPROC,(LONG_PTR)previous);
    goto cleanup;
failed:
    MessageBoxW(owner,L"无法创建名称输入框",L"Snake",MB_OK|MB_ICONERROR);
cleanup:
    if (edit && IsWindow(edit)) DestroyWindow(edit);
    if (editFont) DeleteObject(editFont);
    if (font) DeleteObject(font);
    if (result>=0) SetFocus(owner);
    GuiInputInit();
    return result;
}
