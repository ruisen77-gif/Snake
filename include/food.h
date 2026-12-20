#ifndef FOOD_H
#define FOOD_H

#include "snake.h"

/* 食物的数据结构 */
typedef struct {
    int x;
    int y;
} Food;

/* 判断指定位置是否有蛇身 */
int IsFoodOnSnake(int x, int y, const Snake *snake);

/* 生成食物 */
int GenerateFood(Food *food, const Snake *snake, const Food *exclude);

#endif
