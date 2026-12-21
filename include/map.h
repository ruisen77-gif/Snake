#ifndef MAP_H
#define MAP_H

#include "config.h"
#include <wchar.h>

/* ================= 地图类型 ================= */

typedef enum
{
    CLASSIC = 0,    // 方寸围城：不可穿墙
    WRAP = 1,       // 环游原野：可穿墙
    ISLAND = 2,     // 四角群岛：可穿墙
    TOWER = 3,      // 双塔长廊：可穿墙
    CORRIDOR = 4,   // 折角回廊：可穿墙
    CROSSROAD = 5   // 交错栈道：可穿墙
} MapMode;

/* ================= 地图数据结构 ================= */

typedef struct
{
    MapMode mode;                           // 地图类型

    int obstacle[MAP_HEIGHT][MAP_WIDTH];    // 障碍物二维数组

    int obstacleCount;                      // 障碍物格子总数

    int canWrap;                            // 是否允许穿墙
} GameMap;

/* ================= 地图初始化 ================= */

/* 根据地图类型初始化地图 */
void InitMap(GameMap *map, MapMode mode);

/* ================= 地图相关判断 ================= */

/* 判断指定坐标是否为障碍物 */
int IsObstacle(const GameMap *map, int x, int y);

/* ================= 地图信息获取 ================= */

/* 获取地图名称 */
const wchar_t *GetMapName(MapMode mode);

/* 获取地图可用格子数量 */
int GetAvailableCellCount(const GameMap *map);

/* ================= 穿墙处理 ================= */

/* 穿墙坐标转换 */
void WrapPosition(int *x, int *y);

#endif