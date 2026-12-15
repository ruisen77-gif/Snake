#ifndef RNAK_H
#define RNAK_H

#define RANK_MAX 10
#define NAME_LEN 20
//排行榜每条数据记录结构体
typedef struct 
{
    char name[NAME_LEN];
    int score;
}RankItem;
//排行榜总表结构体
typedef struct 
{
    RankItem data[RANK_MAX];
    int valid_num;          // 当前榜单有效记录的数量
}RankTable;

void RankInit(RankTable *rt);                                   //初始化排行榜
void RankAdd(RankTable *rt,const char *playername,int score);   //新增游戏成绩
void RankLoad(RankTable *rt,const char *filename);              //加载排行榜数据
void RankSave(const RankTable *rt,const char *filename);        //保存排行榜
void RankRender(const RankTable *rt);                           //打印渲染排行榜

#endif