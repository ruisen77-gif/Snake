#ifndef MAP_H
#define MAP_H

/* 地图类型 */
typedef enum
{
    CLASSIC = 0,    // 经典地图，撞墙结束
    WRAP = 1        // 穿墙地图，从另一端出现
} MapMode;

/* 穿墙坐标转换 */
void WrapPosition(int *x, int *y);

#endif