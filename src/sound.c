#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <string.h>

#include "sound.h"

/* ================= 音频参数 ================= */

#define SAMPLE_RATE 22050       // 采样率
#define MAX_DURATION 1000       // 最大音效时长（毫秒）
#define WAV_HEADER_SIZE 44      // WAV文件头大小

#define MAX_SAMPLES \
    (SAMPLE_RATE * MAX_DURATION / 1000)

#define PI 3.14159265358979323846

/* ================= 音效数据 ================= */

/*
 * 使用8位单声道PCM音频
 * 每个采样点占用1字节
 */
static unsigned char sounds[SOUND_COUNT]
                            [WAV_HEADER_SIZE + MAX_SAMPLES];

/* 音效开关 */
static int soundEnabled = 1;

/* 初始化标记 */
static int initialized = 0;

/* ================= 数据写入函数 ================= */

/* 写入16位小端整数 */
static void Write16(unsigned char *p, unsigned int value)
{
    p[0] = (unsigned char)(value & 0xFF);
    p[1] = (unsigned char)((value >> 8) & 0xFF);
}

/* 写入32位小端整数 */
static void Write32(unsigned char *p, unsigned int value)
{
    p[0] = (unsigned char)(value & 0xFF);
    p[1] = (unsigned char)((value >> 8) & 0xFF);
    p[2] = (unsigned char)((value >> 16) & 0xFF);
    p[3] = (unsigned char)((value >> 24) & 0xFF);
}

/* ================= WAV文件头 ================= */

/* 创建标准PCM格式WAV文件头 */
static void CreateWavHeader(unsigned char *buffer,
                            int dataSize)
{
    memcpy(buffer, "RIFF", 4);

    Write32(buffer + 4, 36 + dataSize);

    memcpy(buffer + 8, "WAVE", 4);

    memcpy(buffer + 12, "fmt ", 4);

    Write32(buffer + 16, 16);

    Write16(buffer + 20, 1);          // PCM格式
    Write16(buffer + 22, 1);          // 单声道

    Write32(buffer + 24, SAMPLE_RATE);
    Write32(buffer + 28, SAMPLE_RATE);

    Write16(buffer + 32, 1);          // 块对齐
    Write16(buffer + 34, 8);          // 8位采样

    memcpy(buffer + 36, "data", 4);

    Write32(buffer + 40, dataSize);
}

/* ================= 音效生成 ================= */

/*
 * 功能：生成一组连续音符
 *
 * type：音效类型
 * frequencies：音符频率数组
 * noteCount：音符数量
 * noteMs：每个音符的持续时间
 */
static void CreateSound(SoundType type,
                        const int frequencies[],
                        int noteCount,
                        int noteMs)
{
    int samplesPerNote;
    int totalSamples;

    unsigned char *buffer;
    unsigned char *data;

    /* 检查参数 */
    if ((unsigned int)type >= SOUND_COUNT ||
        frequencies == NULL ||
        noteCount <= 0 ||
        noteMs <= 0 ||
        noteMs > MAX_DURATION / noteCount)
    {
        return;
    }

    /* 计算采样点数量 */
    samplesPerNote = SAMPLE_RATE * noteMs / 1000;

    totalSamples = samplesPerNote * noteCount;

    if (totalSamples > MAX_SAMPLES)
    {
        return;
    }

    /* 获取当前音效缓冲区 */
    buffer = sounds[type];

    /* 创建WAV文件头 */
    CreateWavHeader(buffer, totalSamples);

    /* 跳过文件头，定位到音频数据区 */
    data = buffer + WAV_HEADER_SIZE;

    /* 依次生成每个音符 */
    for (int i = 0; i < noteCount; i++)
    {
        double frequency = frequencies[i];

        for (int j = 0; j < samplesPerNote; j++)
        {
            /* 当前采样时间 */
            double t = (double)j / SAMPLE_RATE;

            /* 音符播放进度 */
            double progress =
                (double)j / (samplesPerNote - 1);

            /* 生成正弦波 */
            double wave =
                sin(2.0 * PI * frequency * t);

            /* 音量逐渐衰减，减少爆音 */
            double envelope =
                (1.0 - progress) * (1.0 - progress);

            /* 音频数据下标 */
            int index = i * samplesPerNote + j;

            /* 转换为8位无符号PCM数据 */
            data[index] = (unsigned char)
                (128.0 + 65.0 * wave * envelope);
        }
    }
}

/* ================= 初始化音效 ================= */

void SoundInit(void)
{
    if (initialized)
    {
        return;
    }

    /* 菜单切换 */
    const int menuMove[] = {600};

    /* 确认选择 */
    const int confirm[] = {660, 880};

    /* 吃普通食物 */
    const int eat[] = {1000};

    /* 吃红色食物 */
    const int eatRed[] = {784, 988, 1319};

    /* 暂停游戏 */
    const int pause[] = {660, 440};

    /* 游戏失败 */
    const int gameover[] = {523, 392, 294, 196};

    /* 游戏胜利 */
    const int win[] = {523, 659, 784, 1047, 1319};

    /* 生成七种音效 */
    CreateSound(SOUND_MENU_MOVE, menuMove, 1, 45);

    CreateSound(SOUND_CONFIRM, confirm, 2, 60);

    CreateSound(SOUND_EAT, eat, 1, 90);

    CreateSound(SOUND_EAT_RED, eatRed, 3, 80);

    CreateSound(SOUND_PAUSE, pause, 2, 80);

    CreateSound(SOUND_GAMEOVER, gameover, 4, 150);

    CreateSound(SOUND_WIN, win, 5, 150);

    initialized = 1;
}

/* ================= 播放音效 ================= */

void SoundPlay(SoundType type)
{
    /* 未初始化或音效已关闭 */
    if (!initialized || !soundEnabled)
    {
        return;
    }

    /* 防止数组越界 */
    if ((unsigned int)type >= SOUND_COUNT)
    {
        return;
    }

    /* 异步播放内存中的WAV音频 */
    PlaySoundA(
        (LPCSTR)sounds[type],
        NULL,
        SND_MEMORY | SND_ASYNC | SND_NODEFAULT
    );
}

/* ================= 音效开关 ================= */

void SoundSetEnabled(int enabled)
{
    soundEnabled = (enabled != 0);

    /* 关闭音效时立即停止播放 */
    if (!soundEnabled)
    {
        PlaySoundA(NULL, NULL, 0);
    }
}

/* 获取音效开关状态 */
int SoundIsEnabled(void)
{
    return soundEnabled;
}

/* ================= 关闭音效系统 ================= */

void SoundShutdown(void)
{
    /* 停止正在播放的音效 */
    PlaySoundA(NULL, NULL, 0);

    initialized = 0;
}