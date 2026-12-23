#ifndef SNAKE_GUI_H
#define SNAKE_GUI_H
#include <windows.h>

/* 单窗口模块。创建、绘制、消息处理和销毁均在主线程执行。 */
int GuiInit(const wchar_t *title, int width, int height);
void GuiShutdown(void);
HWND GuiWindow(void);
int GuiIsActive(void);

/* 每轮循环调用。关闭窗口或收到退出消息时返回 0。 */
int GuiPumpMessages(void);

/* 在内存位图上完成一帧后再提交。HDC 由模块持有，不要自行释放。 */
HDC GuiBeginFrame(COLORREF background);
void GuiPresent(void);
void GuiFillRect(HDC dc, int x, int y, int w, int h, COLORREF color);
/* 可选的消息观察函数，参数末尾为逻辑画布宽高。 */
typedef void (*GuiMessageHook)(HWND,UINT,WPARAM,LPARAM,int,int);
void GuiSetMessageHook(GuiMessageHook hook);
#endif
