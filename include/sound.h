#ifndef SOUND_H
#define SOUND_H

/* ================= 音效类型 ================= */

typedef enum
{
    SOUND_MENU_MOVE = 0,    // 菜单切换
    SOUND_CONFIRM,          // 确认选择
    SOUND_EAT,              // 吃普通食物
    SOUND_EAT_RED,          // 吃红色食物
    SOUND_PAUSE,            // 暂停游戏
    SOUND_GAMEOVER,         // 游戏失败
    SOUND_WIN,              // 游戏胜利

    SOUND_COUNT             // 音效总数
} SoundType;

/* ================= 音效相关函数 ================= */

/* 初始化音效系统 */
void SoundInit(void);

/* 播放指定音效 */
void SoundPlay(SoundType type);

/* 设置音效开关 */
void SoundSetEnabled(int enabled);

/* 获取当前音效开关状态 */
int SoundIsEnabled(void);

/* 关闭音效系统 */
void SoundShutdown(void);

#endif