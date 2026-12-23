#ifndef NAME_H
#define NAME_H

#include <wchar.h>

/* 玩家名称输入场景 */
typedef enum
{
    NAME_INIT,      // 首次启动游戏
    NAME_CHANGE     // 修改玩家名称
} NameMode;
#endif
