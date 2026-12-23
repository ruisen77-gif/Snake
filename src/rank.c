#include "rank.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <errno.h>
#include <io.h>

// 六张地图各自的排行榜存档文件
// 前两个文件名保持不变，兼容旧版排行榜数据
static const wchar_t *g_rankFiles[RANK_MAP_COUNT] =
{
    L"rank_classic.dat",     // 0：方寸围城
    L"rank_wrap.dat",        // 1：环游原野
    L"rank_island.dat",      // 2：四角群岛
    L"rank_tower.dat",       // 3：双塔长廊
    L"rank_corridor.dat",    // 4：折角回廊
    L"rank_crossroad.dat"    // 5：交错栈道
};

// 六张地图对应的排行榜显示名称
static const wchar_t *g_rankNames[RANK_MAP_COUNT] =
{
    L"方寸围城",
    L"环游原野",
    L"四角群岛",
    L"双塔长廊",
    L"折角回廊",
    L"交错栈道"
};

// 根据地图类型返回存档文件名
const wchar_t *RankFileForMap(int mapType)
{
    // 下标越界直接返回空指针，调用方需自行判空
    if (mapType < 0 || mapType >= RANK_MAP_COUNT)
        return NULL;
    return g_rankFiles[mapType];
}

// 根据地图类型返回地图显示名称
const wchar_t *RankMapName(int mapType)
{
    if (mapType < 0 || mapType >= RANK_MAP_COUNT)
        return NULL;
    return g_rankNames[mapType];
}

/* 初始化排行榜 */
void RankInit(RankTable *rt)
{
    if (rt == NULL)
        return;

    /* 清空整个排行榜结构体 */
    memset(rt, 0, sizeof(*rt));
}

//冒泡排序
static void RankSort(RankTable *rt)
{
    for (int i = 0;i < rt->valid_num - 1;i++)
    {
        for (int j = 0; j < rt->valid_num - i - 1;j++)
        {
            if (rt->data[j].score < rt->data[j+1].score)
            {
                RankItem temp = rt->data[j];
                rt->data[j] = rt->data[j+1];
                rt->data[j+1] = temp;
            }
        }
    }
}

// 添加一条成绩：未满直接追加；已满只有超过最后一名才替换；最后统一重排
void RankAdd(RankTable *rt, const wchar_t *playername, int score)
{
    // 防御空指针，避免崩溃
    if (rt == NULL || playername == NULL)
        return;

    // 榜单还没存满：追加到末尾
    if (rt->valid_num < RANK_MAX)
    {
        // 【修改】用宽字符拷贝，strncpy -> wcsncpy
        wcsncpy(rt->data[rt->valid_num].name, playername, NAME_LEN - 1);
        rt->data[rt->valid_num].name[NAME_LEN - 1] = L'\0';   // 保证结尾
        rt->data[rt->valid_num].score = score;
        rt->valid_num++;
    }
    else
    {
        // 榜单已满：只有分数超过最后一名才替换
        if (score > rt->data[RANK_MAX - 1].score)
        {
            wcsncpy(rt->data[RANK_MAX - 1].name, playername, NAME_LEN - 1);
            rt->data[RANK_MAX - 1].name[NAME_LEN - 1] = L'\0';
            rt->data[RANK_MAX - 1].score = score;
        }
    }

    // 添加完成后重新排序
    RankSort(rt);
}

/* 检查排行榜数据是否合法 */
static int IsRankValid(const RankTable *rt)
{
    if (rt == NULL)
        return 0;

    /* 检查有效记录数量 */
    if (rt->valid_num < 0 ||
        rt->valid_num > RANK_MAX)
    {
        return 0;
    }

    for (int i = 0; i < rt->valid_num; i++)
    {
        /* 分数不能为负数 */
        if (rt->data[i].score < 0)
            return 0;

        /* 玩家名称不能为空 */
        if (rt->data[i].name[0] == L'\0')
            return 0;

        /* 名称必须存在结束符 */
        if (wmemchr(rt->data[i].name,
                    L'\0',
                    NAME_LEN) == NULL)
        {
            return 0;
        }

        /* 排行榜必须按照分数降序排列 */
        if (i > 0 &&
            rt->data[i - 1].score < rt->data[i].score)
        {
            return 0;
        }
    }

    return 1;
}

/* 从文件加载排行榜 */
RankLoadResult RankLoad(RankTable *rt,
                        const wchar_t *filename)
{
    if (rt == NULL)
        return RANK_LOAD_ERROR;

    /* 默认初始化为空榜 */
    RankInit(rt);

    if (filename == NULL)
        return RANK_LOAD_ERROR;

    /* 打开排行榜文件 */
    FILE *fp = _wfopen(filename, L"rb");

    if (fp == NULL)
    {
        /* 首次运行，文件尚未创建 */
        if (errno == ENOENT)
            return RANK_LOAD_NOT_FOUND;

        /* 其他文件打开错误 */
        return RANK_LOAD_ERROR;
    }

    /* 使用临时结构体读取数据 */
    RankTable temp = {0};

    /* 读取有效记录数量和完整排行榜 */
    int readOK =
        fread(&temp.valid_num, sizeof(int), 1, fp) == 1 &&
        fread(temp.data, sizeof(RankItem),
              RANK_MAX, fp) == RANK_MAX;

    /* 检查文件是否存在多余数据 */
    int extra = readOK ? fgetc(fp) : EOF;

    /* 检查读取过程中是否出现错误 */
    int readError = ferror(fp);

    if (fclose(fp) != 0 || readError)
        return RANK_LOAD_ERROR;

    /* 检查文件完整性 */
    if (!readOK || extra != EOF)
        return RANK_LOAD_CORRUPT;

    /* 检查排行榜内容是否合法 */
    if (!IsRankValid(&temp))
        return RANK_LOAD_CORRUPT;

    /* 全部检查通过后更新排行榜 */
    *rt = temp;

    return RANK_LOAD_OK;
}

/* 安全保存排行榜 */
int RankSave(const RankTable *rt,
             const wchar_t *filename)
{
    if (rt == NULL || filename == NULL)
        return 0;

    /* 保存前再次检查数据 */
    if (!IsRankValid(rt))
        return 0;

    wchar_t tempFile[MAX_PATH];

    /* 在当前目录创建唯一的临时文件 */
    if (GetTempFileNameW(L".", L"SNK",
                         0, tempFile) == 0)
    {
        return 0;
    }

    FILE *fp = _wfopen(tempFile, L"wb");

    if (fp == NULL)
    {
        DeleteFileW(tempFile);
        return 0;
    }

    int success = 1;

    /* 写入有效记录数量 */
    if (fwrite(&rt->valid_num,
               sizeof(int), 1, fp) != 1)
    {
        success = 0;
    }

    /* 写入全部排行榜记录 */
    if (success &&
        fwrite(rt->data, sizeof(RankItem),
               RANK_MAX, fp) != RANK_MAX)
    {
        success = 0;
    }

    /* 刷新C语言文件缓冲区 */
    if (success && fflush(fp) != 0)
    {
        success = 0;
    }

    /* 将数据提交到磁盘 */
    if (success && _commit(_fileno(fp)) != 0)
    {
        success = 0;
    }

    /* 无论是否成功，都必须关闭文件 */
    if (fclose(fp) != 0)
    {
        success = 0;
    }

    /* 写入失败，删除临时文件 */
    if (!success)
    {
        DeleteFileW(tempFile);
        return 0;
    }

    /* 使用临时文件替换原排行榜 */
    if (!MoveFileExW(tempFile,
                     filename,
                     MOVEFILE_REPLACE_EXISTING |
                     MOVEFILE_WRITE_THROUGH))
    {
        DeleteFileW(tempFile);
        return 0;
    }

    return 1;
}
