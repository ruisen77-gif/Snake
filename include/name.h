#ifndef NAME_H
#define NAME_H

#include <wchar.h>

/* 玩家名称输入场景 */
typedef enum
{
    NAME_INIT,      // 首次启动游戏
    NAME_CHANGE     // 修改玩家名称
} NameMode;

/*
 * 读取玩家名称
 * buf：存储玩家名称的缓冲区
 * maxLen：缓冲区最大容量
 * mode：名称输入场景
 * 返回1：输入成功
 * 返回0：取消输入或读取失败
 */
int ReadName(wchar_t *buf, int maxLen, NameMode mode);

#endif