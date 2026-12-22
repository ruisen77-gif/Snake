#include <stdlib.h>

#include "food.h"
#include "config.h"

/* ================= 蛇身位置检测 ================= */

/*
 * 功能：判断指定位置是否有蛇身
 *
 * 返回1：该位置有蛇
 * 返回0：该位置没有蛇
 */
int IsFoodOnSnake(int x, int y, const Snake *snake)
{
    const SnakeNode *current;

    /* 检查参数 */
    if (snake == NULL)
        return 0;
        

    /* 从蛇头开始遍历 */
    current = snake->head;

    while (current != NULL)
    {
        /* 判断坐标是否重合 */
        if (current->x == x && current->y == y)
        {
            return 1;
        }

        current = current->next;
    }

    return 0;
}

/* ================= 食物生成 ================= */

/*
 * 功能：随机生成食物
 *
 * 参数：
 * food：需要生成的食物
 * snake：当前蛇身
 * exclude：需要避开的另一份食物
 * map：当前游戏地图
 *
 * 返回值：
 * 1：生成成功
 * 0：参数无效或没有可用位置
 */
int GenerateFood(Food *food,
                 const Snake *snake,
                 const Food *exclude,
                 const GameMap *map)
{
    /* 存储所有合法位置的坐标 */
    int emptyX[MAP_WIDTH * MAP_HEIGHT];
    int emptyY[MAP_WIDTH * MAP_HEIGHT];

    int count = 0;
    int x, y;
    int i;

    /* 1. 检查参数是否合法 */
    if (food == NULL || snake == NULL || map == NULL)
    {
        return 0;
    }

    /* 2. 遍历整个地图 */
    for (y = 0; y < MAP_HEIGHT; y++)
    {
        for (x = 0; x < MAP_WIDTH; x++)
        {
            /* 3. 跳过障碍物所在位置 */
            if (IsObstacle(map, x, y))
            {
                continue;
            }

            /* 4. 跳过另一份食物所在位置 */
            if (exclude != NULL &&
                x == exclude->x &&
                y == exclude->y)
            {
                continue;
            }

            /* 5. 跳过蛇身所在位置 */
            if (IsFoodOnSnake(x, y, snake))
            {
                continue;
            }

            /* 6. 保存合法位置 */
            emptyX[count] = x;
            emptyY[count] = y;

            count++;
        }
    }

    /* 7. 地图没有空位 */
    if (count == 0)
    {
        return 0;
    }

    /* 8. 随机选择一个合法位置 */
    i = rand() % count;

    /* 9. 更新食物坐标 */
    food->x = emptyX[i];
    food->y = emptyY[i];

    return 1;
}