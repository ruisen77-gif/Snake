#ifndef MENU_H
#define MENU_H

#include "input.h"
#include <wchar.h>

typedef enum
{
    MENU_START,       // 开始游戏
    MENU_CONTINUE,    // 继续游戏
    MENU_HELP,        // 玩法说明
    MENU_RANK,        // 查看排行榜
    MENU_RENAME,      // 修改玩家名称
    MENU_EXIT         // 退出游戏
} MenuState;

/* 主菜单选项总数，用于控制菜单绘制和局部刷新 */
#define MENU_COUNT 6

/* 初始化菜单 */
void MenuInit(MenuState *State);                        

/* 绘制主菜单及当前玩家名称 */
void MenuRender(MenuState State, const wchar_t *playerName);                      

/* 绘制主菜单 */
void MenuHandleInput(MenuState *State,InputKey key);    

/* 判断是否按下确认键 */
int MenuIsConfirmed(void);  

/* 清除确认标志 */
void MenuClearConfirmed(void);                          

// 通用选项选择器：标题 + 选项数组 + 选项个数 + 默认下标
// 返回选中下标 0 ~ count-1；按 ESC 返回 -1
int ChooseSetting(const wchar_t *title, const wchar_t *items[], 
    int count, int def);

/* 设置继续游戏选项是否可用 */
void MenuSetCanContinue(int enabled);

/* 显示游戏玩法说明 */
void ShowHelp(void);

#endif
