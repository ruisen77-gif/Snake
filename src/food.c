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
 * 随机生成食物
 * 返回 1：生成成功
 * 返回 0：地图已经没有空位
 */
int GenerateFood(Food *food, const Snake *snake)
{
    //一共800个位置
    int emptyX[MAP_WIDTH * MAP_HEIGHT]; //记录空位的x坐标
    int emptyY[MAP_WIDTH * MAP_HEIGHT]; //记录空位的y坐标
    int count = 0;
    int x, y;
    int i;

    if (food == NULL || snake == NULL)
        return 0;

    /* 找出所有没有蛇身的位置 */
    for (y = 0; y < MAP_HEIGHT; y++)
    {
        for (x = 0; x < MAP_WIDTH; x++)
        {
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

