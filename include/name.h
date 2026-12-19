#ifndef NAME_H
#define NAME_H

#include <wchar.h>                  // 玩家名用 wchar_t 存储

// 读取玩家名称
// buf：输出缓冲，调用方提供，长度至少 maxLen 个 wchar_t
// maxLen：缓冲能存放的最大字符数（含字符串结束符）
// 返回 1：输入完成；返回 0：用户按 ESC 取消
int ReadName(wchar_t *buf, int maxLen);

#endif
