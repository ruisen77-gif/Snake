#include "rank.h"
#include <stdio.h>
#include <string.h>

void RankInit(RankTable *rt)//初始化排行榜
{
    rt->valid_num = 0;
    //遍历数组，初始化每一条记录
    for (int i = 0;i < RANK_MAX;i++)
    {
        rt->data[i].name[0] = '\0';
        rt->data[i].score = 0;
    }
}    

static void RankSort(RankTable *rt)//冒泡排序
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

void RankAdd(RankTable *rt,const char *player_name,int score)//新增游戏成绩
{
    //榜单还没存满
    if (rt->valid_num < RANK_MAX)
    {
        //拷贝玩家名字
        strncpy(rt->data[rt->valid_num].name,player_name,NAME_LEN -1);
        rt->data[rt->valid_num].name[NAME_LEN-1] = '\0';
        rt->data[rt->valid_num].score = score;
        rt->valid_num++;
    }
    else 
    {   //榜单已满，只有超过最后一名才替换
        if (score > rt->data[RANK_MAX-1].score)
        {
            strncpy(rt->data[rt->valid_num - 1].name,player_name,NAME_LEN -1);
            rt->data[RANK_MAX-1].name[NAME_LEN-1] = '\0';
            rt->data[RANK_MAX-1].score = score;
        }
    }
    RankSort(rt);       //添加完成后重新排序
}
void RankLoad(RankTable *rt,const char *filename)//加载排行榜数据
{
    //二进制读模式打开文件
    FILE *fp = fopen(filename,"rb");
    if (fp == NULL)
    {
        //文件不存在，初始化空榜单
        RankInit(rt);
        return ;
    }
    //读取有效记录数量，读取失败则重置榜单
    if (fread(&rt->valid_num,sizeof(int),1,fp) != 1)
    {
        RankInit(rt);
        fclose(fp);
        return ;
    }
    //读取全部榜单数据
    fread(rt->data,sizeof(RankItem),RANK_MAX,fp);
    fclose(fp);
}

void RankSave(const RankTable *rt,const char *filename)//保存排行榜
{
    //二进制写模式
    FILE *fp = fopen(filename,"wb");
    if (fp == NULL)
    {
        return ;
    }
    //写入有效记录的数量
    fwrite(&rt->valid_num,sizeof(int),1,fp);
    //写入整个榜单数组
    fwrite(rt->data,sizeof(RankItem),RANK_MAX,fp);
    fclose(fp);
}

void RankRender(const RankTable *rt) //打印渲染排行榜
{
    printf("=====================================\n");
    printf("            排行榜 TOP10             \n");
    printf("=====================================\n");
    printf("\n");
    printf("    排名 | 玩家名称 | 分数\n");
    printf("    ---------------------\n");

    // 打印已经存在的记录
    for (int i = 0; i < rt->valid_num; i++)
    {
        printf("     %-3d   %-10s %d\n",
               i + 1,
               rt->data[i].name,
               rt->data[i].score);
    }

    // 不足 10 条的空位填充默认标记
    for (int i = rt->valid_num; i < RANK_MAX; i++)
    {
        printf("     %-3d   ------     0\n", i + 1);
    }
    printf("\n");
}
