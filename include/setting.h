
#ifndef SETTING_H
#define SETTING_H

#include <windows.h>
<<<<<<< HEAD
=======
#include <wchar.h>
>>>>>>> main
#include "input.h"
#include "rank.h"

/* ================= 设置界面接口 ================= */


// 设置界面运行结果
typedef enum
{
    SETTING_CANCEL = 0,     // 取消选择
    SETTING_CONFIRM = 1     // 确认开始游戏
} SettingResult;

<<<<<<< HEAD
// 初始化并运行游戏设置界面
// mapIndex：返回选择的地图编号（0~5）
// level：返回选择的速度档位（1~5）
// 返回：SETTING_CONFIRM 或 SETTING_CANCEL
SettingResult SettingRun(int *mapIndex, int *level);
=======
/*
 * 功能：初始化并运行游戏设置界面
 *
 * mapIndex：返回选择的地图编号
 * level：返回选择的速度档位
 * playerName：当前玩家名称
 *
 * 返回值：
 * SETTING_CONFIRM：确认开始游戏
 * SETTING_CANCEL：取消选择
 */
SettingResult SettingRun(int *mapIndex,
                         int *level,
                         const wchar_t *playerName);
>>>>>>> main

#endif
