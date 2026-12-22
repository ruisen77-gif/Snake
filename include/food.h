#ifndef FOOD_H
#define FOOD_H

#include "snake.h"
#include "map.h"

/* ================= 食物数据结构 ================= */

typedef struct
{
    int x;      // 食物横坐标
    int y;      // 食物纵坐标
} Food;

/* ================= 食物相关函数 ================= */

/* 判断指定位置是否有蛇身 */
int IsFoodOnSnake(int x, int y, const Snake *snake);

/* 随机生成食物 */
int GenerateFood(Food *food,
                 const Snake *snake,
                 const Food *exclude,
                 const GameMap *map);

#endif