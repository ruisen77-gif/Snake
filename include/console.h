#ifndef CONSOLE_H
#define CONSOLE_H

/* 清空控制台并将光标移动到左上角 */
void ClearScreen(void);

/* 隐藏控制台光标 */
void HideCursor(void);

/* 恢复控制台光标显示 */
void RestoreConsoleCursor(void);

#endif