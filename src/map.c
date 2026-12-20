#include "config.h"
#include "map.h"

/*
 * 功能：穿墙坐标转换
 *
 * 参数：
 * x：下一步蛇头横坐标的地址
 * y：下一步蛇头纵坐标的地址
 *
 * 当蛇头越过地图边界时，
 * 将坐标转换到地图另一端。
 */
void WrapPosition(int *x, int *y)
{
    /* 处理左右穿墙 */
    *x = (*x + MAP_WIDTH) % MAP_WIDTH;

    /* 处理上下穿墙 */
    *y = (*y + MAP_HEIGHT) % MAP_HEIGHT;
}