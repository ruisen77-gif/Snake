#include "map.h"
#include <string.h>

/* ================= 内部辅助函数 ================= */

/*
 * 功能：在指定位置添加一个障碍物
 *
 * 如果坐标越界或该位置已有障碍物，
 * 则不进行重复添加。
 */
static void AddObstacle(GameMap *map, int x, int y)
{
    /* 检查坐标是否合法 */
    if (x < 0 || x >= MAP_WIDTH ||
        y < 0 || y >= MAP_HEIGHT)
    {
        return;
    }

    /* 防止重复添加障碍物 */
    if (map->obstacle[y][x] == 0)
    {
        map->obstacle[y][x] = 1;

        map->obstacleCount++;
    }
}

/*
 * 功能：生成矩形障碍物
 *
 * x、y：矩形左上角坐标
 * width：矩形宽度
 * height：矩形高度
 */
static void AddRectangle(GameMap *map, int x, int y,
                         int width, int height)
{
    int i, j;

    for (i = y; i < y + height; i++)
    {
        for (j = x; j < x + width; j++)
        {
            AddObstacle(map, j, i);
        }
    }
}

/* ================= 地图生成函数 ================= */

/*
 * 地图03：四角群岛
 * 四个对称的矩形障碍物
 */
static void CreateIslandMap(GameMap *map)
{
    /* 左上角 */
    AddRectangle(map, 7, 4, 5, 3);

    /* 右上角 */
    AddRectangle(map, 28, 4, 5, 3);

    /* 左下角 */
    AddRectangle(map, 7, 13, 5, 3);

    /* 右下角 */
    AddRectangle(map, 28, 13, 5, 3);
}

/*
 * 地图04：双塔长廊
 * 左右竖墙和上下横墙
 */
static void CreateTowerMap(GameMap *map)
{
    /* 左侧竖墙 */
    AddRectangle(map, 9, 3, 1, 5);
    AddRectangle(map, 9, 12, 1, 5);

    /* 右侧竖墙 */
    AddRectangle(map, 30, 3, 1, 5);
    AddRectangle(map, 30, 12, 1, 5);

    /* 上方横墙 */
    AddRectangle(map, 15, 5, 10, 1);

    /* 下方横墙 */
    AddRectangle(map, 15, 14, 10, 1);
}

/*
 * 地图05：折角回廊
 * 四个折角墙体和内部短墙
 */
static void CreateCorridorMap(GameMap *map)
{
    /* 左上角 */
    AddRectangle(map, 5, 3, 10, 1);
    AddRectangle(map, 5, 3, 1, 5);

    /* 右上角 */
    AddRectangle(map, 25, 3, 10, 1);
    AddRectangle(map, 34, 3, 1, 5);

    /* 左下角 */
    AddRectangle(map, 5, 16, 10, 1);
    AddRectangle(map, 5, 12, 1, 5);

    /* 右下角 */
    AddRectangle(map, 25, 16, 10, 1);
    AddRectangle(map, 34, 12, 1, 5);

    /* 内部左侧短墙 */
    AddRectangle(map, 15, 6, 1, 3);
    AddRectangle(map, 15, 11, 1, 3);

    /* 内部右侧短墙 */
    AddRectangle(map, 24, 6, 1, 3);
    AddRectangle(map, 24, 11, 1, 3);
}

/*
 * 地图06：交错栈道
 * 上下交错排列的墙体
 */
static void CreateCrossroadMap(GameMap *map)
{
    /* 上方竖墙 */
    AddRectangle(map, 8, 0, 1, 8);
    AddRectangle(map, 19, 0, 1, 7);

    /* 下方竖墙 */
    AddRectangle(map, 31, 12, 1, 8);
    AddRectangle(map, 20, 13, 1, 7);

    /* 上方短横墙 */
    AddRectangle(map, 12, 4, 5, 1);
    AddRectangle(map, 24, 4, 5, 1);

    /* 下方短横墙 */
    AddRectangle(map, 11, 15, 5, 1);
    AddRectangle(map, 23, 15, 5, 1);
}

/* ================= 地图初始化 ================= */

/*
 * 功能：初始化指定类型的地图
 */
void InitMap(GameMap *map, MapMode mode)
{
    /* 清空地图全部数据 */
    memset(map, 0, sizeof(*map));

    /* 保存地图类型 */
    map->mode = mode;

    /* 除方寸围城外，其余地图均可穿墙 */
    map->canWrap = (mode != CLASSIC);

    /* 根据地图类型生成障碍物 */
    switch (mode)
    {
        case CLASSIC:
        case WRAP:
            /* 原有两张地图没有障碍物 */
            break;

        case ISLAND:
            CreateIslandMap(map);
            break;

        case TOWER:
            CreateTowerMap(map);
            break;

        case CORRIDOR:
            CreateCorridorMap(map);
            break;

        case CROSSROAD:
            CreateCrossroadMap(map);
            break;

        default:
            /* 非法地图类型恢复为经典地图 */
            map->mode = CLASSIC;
            map->canWrap = 0;
            break;
    }
}

/* ================= 地图相关判断 ================= */

/*
 * 功能：判断指定位置是否存在障碍物
 *
 * 返回1：存在障碍物
 * 返回0：不存在障碍物
 */
int IsObstacle(const GameMap *map, int x, int y)
{
    /* 防止数组越界 */
    if (x < 0 || x >= MAP_WIDTH ||
        y < 0 || y >= MAP_HEIGHT)
    {
        return 0;
    }

    return map->obstacle[y][x];
}

/* ================= 地图信息获取 ================= */

/*
 * 功能：根据地图类型获取地图名称
 */
const wchar_t *GetMapName(MapMode mode)
{
    switch (mode)
    {
        case CLASSIC:
            return L"方寸围城";

        case WRAP:
            return L"环游原野";

        case ISLAND:
            return L"四角群岛";

        case TOWER:
            return L"双塔长廊";

        case CORRIDOR:
            return L"折角回廊";

        case CROSSROAD:
            return L"交错栈道";

        default:
            return L"未知地图";
    }
}

/*
 * 功能：获取地图可用格子数量
 */
int GetAvailableCellCount(const GameMap *map)
{
    return MAP_WIDTH * MAP_HEIGHT
           - map->obstacleCount;
}

/* ================= 穿墙处理 ================= */

/*
 * 功能：穿墙坐标转换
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