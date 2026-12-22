#ifndef CONSOLE_H
#define CONSOLE_H

#include "config.h"

/* 每个地图格子占用两个字符 */
#define CELL_WIDTH 2

/* 游戏画面总宽度，包含左右边框 */
#define FRAME_COLS (MAP_WIDTH * CELL_WIDTH + 2)

/* 游戏画面总高度，包含边框和状态栏 */
#define FRAME_ROWS (MAP_HEIGHT + 5)

/* 清空控制台 */
void ClearScreen(void);

/* 隐藏光标 */
void HideCursor(void);

/* 恢复光标 */
void RestoreConsoleCursor(void);

/* 初始化自适应显示 */
int InitDisplay(void);  /* 自动缩放成功返回 1 */

/* 恢复原来的显示设置 */
void RestoreDisplay(void);

/* 调整缩放大小 */
int ScaleDisplay(int step);

/* 检测窗口尺寸是否改变 */
int DisplayChanged(void);

/* 获取缩放操作提示 */
const char *DisplayHint(void);

/* 计算地图居中位置 */
void FramePosition(int *left, int *top);

/* 关闭控制台快速编辑模式 */
void DisableQuickEdit(void);

/* 恢复控制台输入模式 */
void RestoreInputMode(void);

#endif