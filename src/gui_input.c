#include "gui.h"
#include "gui_input.h"

/* 由窗口线程写入并读取队列。失焦时丢弃旧操作，单独保留暂停信号。 */
enum { CAPACITY = 64 };
static GuiEvent queue[CAPACITY];
static int first, count, lost;

void GuiInputClear(void) { first = count = 0; }

static void Push(GuiEvent event)
{
    if (count == CAPACITY) return;
    queue[(first + count) % CAPACITY] = event;
    ++count;
}

int GuiNextEvent(GuiEvent *event)
{
    if (!event) return 0;
    if (lost)
    {
        lost = 0;
        *event = (GuiEvent){.type = GUI_FOCUS_LOST};
        return 1;
    }
    if (!count) return 0;
    *event = queue[first];
    first = (first + 1) % CAPACITY;
    --count;
    return 1;
}

static InputKey TranslateKey(WPARAM k)
{
    switch (k)
    {
        case 'W': case VK_UP: return INPUT_UP;
        case 'S': case VK_DOWN: return INPUT_DOWN;
        case 'A': case VK_LEFT: return INPUT_LEFT;
        case 'D': case VK_RIGHT: return INPUT_RIGHT;
        case VK_SPACE: return INPUT_PAUSE;
        case VK_RETURN: return INPUT_CONFIRM;
        case VK_ESCAPE: return INPUT_EXIT;
        case VK_F2: return INPUT_ZOOM_OUT;
        case VK_F3: return INPUT_ZOOM_IN;
        case VK_F4: return INPUT_AUTO;
        case VK_F5: return INPUT_SOUND;
    }
    if (k >= '1' && k <= '5') return (InputKey)(INPUT_LEVEL_1 + k - '1');
    if (k >= VK_NUMPAD1 && k <= VK_NUMPAD5)
        return (InputKey)(INPUT_LEVEL_1 + k - VK_NUMPAD1);
    return INPUT_NONE;
}

static void Receive(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp,int w,int h)
{
    if (msg == WM_KILLFOCUS || (msg == WM_ACTIVATE && LOWORD(wp)==WA_INACTIVE))
    {
        GuiInputClear();
        lost = 1;
        return;
    }
    if (msg != WM_KEYDOWN && msg != WM_LBUTTONDOWN && msg != WM_RBUTTONDOWN)
        return;
    if (!GuiIsActive()) return;
    if (msg == WM_KEYDOWN)
    {
        if (lp & (1L << 30)) return; /* 忽略长按自动重复 */
        InputKey k = TranslateKey(wp);
        if (k != INPUT_NONE) Push((GuiEvent){.type=GUI_KEY,.key=k});
        return;
    }
    RECT r;
    int x=(short)LOWORD(lp), y=(short)HIWORD(lp);
    if (!GetClientRect(hwnd,&r) || x<0 || y<0 || x>=r.right || y>=r.bottom) return;
    Push((GuiEvent){.type=GUI_CLICK,
        .button=msg==WM_LBUTTONDOWN ? MOUSE_LEFT_CLICK : MOUSE_RIGHT_CLICK,
        .x=(int)((long long)x*w/r.right),.y=(int)((long long)y*h/r.bottom)});
}

void GuiInputInit(void)
{
    GuiInputClear();
    lost = 0;
    GuiSetMessageHook(Receive);
}
