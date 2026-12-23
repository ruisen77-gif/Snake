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
#endif
