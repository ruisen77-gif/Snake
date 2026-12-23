#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include "gui.h"

/* 窗口层不依赖蛇、地图、排行榜或游戏状态。 */
static const wchar_t className[] = L"SnakeEvolution.GdiWindow";
static HINSTANCE instance;
static HWND window;
static HDC buffer;
static HBITMAP bitmap;
static HGDIOBJ previousBitmap;
static int canvasW, canvasH, active, closing;
static ATOM windowClass;
static GuiMessageHook observer;
void GuiSetMessageHook(GuiMessageHook hook) { observer = hook; }

void GuiFillRect(HDC dc, int x, int y, int w, int h, COLORREF color)
{
    if (!dc || w <= 0 || h <= 0) return;
    RECT rect = {x, y, x + w, y + h};
    SetDCBrushColor(dc, color);
    FillRect(dc, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
}

/* 画布尺寸固定。840x524 的 25% 是整数 210x131，不会改变纵横比。 */
static int units,automatic,layoutPending;
static const DWORD frameStyle=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|
                              WS_MINIMIZEBOX|WS_CLIPCHILDREN;

static int SelectUnits(int aw,int ah,int current,int command)
{
    int capX=aw*4/canvasW, capY=ah*4/canvasH;
    int cap=capX<capY?capX:capY;
    if (cap<1) return 0;
    int low=cap<3?cap:3;
    int target=current;
    if (command==VK_F4)
    {
        target=cap*9/10;
        if (cap>=4 && target<4) target=4;
    }
    else if (command==VK_F2) --target;
    else if (command==VK_F3) ++target;
    if (target>cap) target=cap;
    if (target<low) target=low;
    return target;
}

/* command 为 0 时重新检查工作区；显示器几何信息不可用则保留原窗口。 */
static void ApplyLayout(int command)
{
    if (!window || IsIconic(window)) return;
    MONITORINFO mi={0};
    mi.cbSize=sizeof(mi);
    HMONITOR monitor=MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST);
    if (!monitor || !GetMonitorInfoW(monitor,&mi)) return;
    int ww=mi.rcWork.right-mi.rcWork.left, wh=mi.rcWork.bottom-mi.rcWork.top;
    RECT border={0,0,0,0};
    if (!AdjustWindowRect(&border,frameStyle,FALSE)) return;
    int bw=border.right-border.left,bh=border.bottom-border.top;
    int next=SelectUnits(ww-bw-8,wh-bh-8,units,
                         (!command && automatic)?VK_F4:command);
    if (!next) return;
    int w=canvasW*next/4+bw,h=canvasH*next/4+bh;
    if (SetWindowPos(window,NULL,mi.rcWork.left+(ww-w)/2,mi.rcWork.top+(wh-h)/2,
                     w,h,SWP_NOZORDER|SWP_NOACTIVATE))
    {
        units=next;
        if (command) automatic=(command==VK_F4);
        InvalidateRect(window,NULL,FALSE);
    }
}

static LRESULT CALLBACK GuiProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (observer) observer(hwnd,msg,wp,lp,canvasW,canvasH);
    switch (msg)
    {
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            layoutPending=1;
            break;

        case WM_ACTIVATE:
            active = LOWORD(wp) != WA_INACTIVE;
            return 0;

        case WM_ERASEBKGND:
            /* WM_PAINT 覆盖客户区，避免系统提前擦成白色。 */
            return 1;

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC screen = BeginPaint(hwnd, &ps);
            if (screen)
            {
                RECT rc;
                GetClientRect(hwnd, &rc);
                /* 1:1 直接复制。缩放时使用高质量插值。 */
                int ok = 0;
                if (buffer && rc.right == canvasW && rc.bottom == canvasH)
                    ok = BitBlt(screen, 0, 0, canvasW, canvasH,
                                buffer, 0, 0, SRCCOPY);
                else if (buffer && rc.right > 0 && rc.bottom > 0)
                {
                    SetStretchBltMode(screen,HALFTONE);
                    SetBrushOrgEx(screen,0,0,NULL);
                    ok = StretchBlt(screen, 0, 0, rc.right, rc.bottom,
                                    buffer, 0, 0, canvasW, canvasH, SRCCOPY);
                }
                if (!ok) FillRect(screen, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
            }
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_CLOSE:
            /* 交给外层循环退出，避免在消息回调中释放游戏资源。 */
            closing = 1;
            return 0;

        case WM_DESTROY:
            active = 0;
            closing = 1;
            window = NULL;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void GuiShutdown(void)
{
    closing = 1;
    observer = NULL;
    if (window) DestroyWindow(window);
    if (buffer && previousBitmap) SelectObject(buffer, previousBitmap);
    if (buffer) DeleteDC(buffer);
    if (bitmap) DeleteObject(bitmap);
    if (windowClass) UnregisterClassW(className, instance);
    windowClass = 0;
    window = NULL;
    previousBitmap = NULL;
    bitmap = NULL;
    buffer = NULL;
    active = 0;
}

int GuiInit(const wchar_t *title, int width, int height)
{
    if (windowClass || !title || width <= 0 || height <= 0) return 0;
    SetProcessDPIAware();
    units=4;
    automatic=1;
    layoutPending=0;
    canvasW = width;
    canvasH = height;
    closing = 0;
    instance = GetModuleHandleW(NULL);
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = GuiProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = className;
    windowClass = RegisterClassW(&wc);
    if (!windowClass) return 0;

    DWORD style = frameStyle;
    RECT bounds = {0, 0, width, height};
    if (!AdjustWindowRect(&bounds, style, FALSE)) goto fail;
    int w = bounds.right - bounds.left;
    int h = bounds.bottom - bounds.top;
    RECT work;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) goto fail;
    int x = work.left + (work.right - work.left - w) / 2;
    int y = work.top + (work.bottom - work.top - h) / 2;
    window = CreateWindowExW(0, className, title, style, x, y, w, h,
                             NULL, NULL, instance, NULL);
    if (!window) goto fail;

    /* 使用屏幕 DC 创建彩色位图，整段运行期间复用。 */
    HDC screen = GetDC(window);
    if (!screen) goto fail;
    buffer = CreateCompatibleDC(screen);
    bitmap = CreateCompatibleBitmap(screen, width, height);
    ReleaseDC(window, screen);
    if (!buffer || !bitmap) goto fail;
    HGDIOBJ old = SelectObject(buffer, bitmap);
    if (!old || old == HGDI_ERROR) goto fail;
    previousBitmap = old;
    SetBkMode(buffer, TRANSPARENT);
    GuiBeginFrame(RGB(12, 19, 29));
    ApplyLayout(VK_F4);
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    return 1;

fail:
    GuiShutdown();
    return 0;
}

HWND GuiWindow(void) { return window; }

int GuiIsActive(void)
{
    return window && active && !closing && !IsIconic(window)
           && GetForegroundWindow() == window;
}

int GuiPumpMessages(void)
{
    MSG msg;
    while (!closing && PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT) { closing = 1; break; }
        /* 键盘焦点在子输入框时也接收快捷键；不拦截 Alt+F4。 */
        if (msg.message==WM_KEYDOWN && (msg.hwnd==window || IsChild(window,msg.hwnd)) &&
            (msg.wParam==VK_F2 || msg.wParam==VK_F3 || msg.wParam==VK_F4) &&
            GuiIsActive() && !(GetKeyState(VK_CONTROL)&0x8000) &&
            !(GetKeyState(VK_SHIFT)&0x8000))
        {
            if (!(msg.lParam & (1L<<30))) ApplyLayout((int)msg.wParam);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (layoutPending && window && !closing && !IsIconic(window))
    {
        layoutPending=0;
        ApplyLayout(0);
    }
    return window != NULL && !closing;
}

HDC GuiBeginFrame(COLORREF background)
{
    if (!buffer || closing) return NULL;
    GuiFillRect(buffer, 0, 0, canvasW, canvasH, background);
    return buffer;
}

void GuiPresent(void)
{
    if (!window || closing || IsIconic(window)) return;
    InvalidateRect(window, NULL, FALSE);
    UpdateWindow(window);
}
