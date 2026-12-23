#ifndef RANK_H
#define RANK_H

#include <wchar.h>                  //用 wchar_t 存玩家名，支持中文 

#define RANK_MAX 10
#define NAME_LEN 20
#define RANK_MAP_COUNT 6             // 地图数量：6
//排行榜每条数据记录结构体
typedef struct 
{
    wchar_t name[NAME_LEN];
    int score;
}RankItem;
//排行榜总表结构体
typedef struct 
{
    RankItem data[RANK_MAX];
    int valid_num;          // 当前榜单有效记录的数量
}RankTable;

/* 排行榜文件读取状态 */
typedef enum
{
    RANK_LOAD_OK,         // 读取成功
    RANK_LOAD_NOT_FOUND,  // 文件不存在，首次运行
    RANK_LOAD_CORRUPT,    // 文件内容损坏
    RANK_LOAD_ERROR       // 文件读取失败
} RankLoadResult;

void RankInit(RankTable *rt);                                       //清空排行榜
void RankAdd(RankTable *rt, const wchar_t *playername, int score);  //新增游戏成绩
/* 加载排行榜，返回读取状态 */
RankLoadResult RankLoad(RankTable *rt,
                        const wchar_t *filename);

/* 保存排行榜，成功返回1，失败返回0 */
int RankSave(const RankTable *rt,
             const wchar_t *filename);

void RankRender(const RankTable *rt, int mapType);                  //打印渲染排行榜
const wchar_t *RankFileForMap(int mapType);                         //根据地图类型返回对应存档文件名
const wchar_t *RankMapName(int mapType);                            //根据地图类型返回显示用的地图名称
#endif