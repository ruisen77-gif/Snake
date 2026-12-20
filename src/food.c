#include <stdlib.h>

#include "food.h"
#include "config.h"

/*
 * 判断指定位置是否有蛇身
 * 返回 1：该位置有蛇
 * 返回 0：该位置没有蛇
 */
int IsFoodOnSnake(int x, int y, const Snake *snake) {
    const SnakeNode *current;

    if(snake == NULL) 
        return 0;
    
    current = snake->head;

    while(current != NULL) {
        if(current->x == x && current->y ==y) {
            return 1;
        }

        current = current->next;
    }

    return 0;
}

/*
 * 功能：随机生成食物
 *
 * 参数：
 * food：需要生成的食物
 * snake：当前蛇身
 * exclude：需要避开的另一份食物
 *
 * 返回值：
 * 1：生成成功
 * 0：参数无效或没有可用位置
 */
int GenerateFood(Food *food, const Snake *snake, const Food *exclude)
{
    /* 存储所有可用位置的坐标 */
    int emptyX[MAP_WIDTH * MAP_HEIGHT]; 
    int emptyY[MAP_WIDTH * MAP_HEIGHT]; 
    int count = 0;
    int x, y;
    int i;

    /* 检查参数是否合法 */
    if (food == NULL || snake == NULL)
        return 0;

    /* 找出所有没有蛇身的位置 */
    for (y = 0; y < MAP_HEIGHT; y++)
    {
        for (x = 0; x < MAP_WIDTH; x++)
        {
            /* 跳过另一份食物所在的位置 */
            if(exclude != NULL && x == exclude->x && y == exclude->y) {
                continue;
            }
            /* 判断当前位置是否存在蛇身 */
            if (!IsFoodOnSnake(x, y, snake))
            {
                emptyX[count] = x;
                emptyY[count] = y;
                count++;
            }
        }
    }

    /* 地图没有空位 */
    if (count == 0)
        return 0;

    /* 随机选择一个空位 */
    i = rand() % count; //0~(count-1)

    food->x = emptyX[i];
    food->y = emptyY[i];

    return 1;
}

