#ifndef CONFIG_H
#define CONFIG_H

/* ================= 地图配置 ================= */

#define MAP_WIDTH  40           // 地图宽度
#define MAP_HEIGHT 20           // 地图高度
#define MAP_COUNT  6            // 地图总数

/* ================= 蛇身配置 ================= */

#define INITIAL_SNAKE_LENGTH 3  // 蛇的初始长度

/* ================= 速度配置 ================= */

#define LEVEL_MIN 1             // 最低档位
#define LEVEL_MAX 5             // 最高档位
#define DEFAULT_LEVEL 3         // 默认档位

#define INITIAL_SPEED 200       // 第3档初始移动间隔（毫秒）
#define MIN_SPEED 60            // 最小移动间隔（毫秒）
#define SPEED_UP_STEP 10        // 每吃一个食物减少的移动间隔
#define LEVEL_STEP 40           // 相邻档位之间的间隔差

/* ================= 红色食物配置 ================= */

#define RED_EVERY 3             // 每吃3个白色食物尝试生成红色食物
#define RED_MS 8000             // 红色食物存在时间（毫秒）
#define RED_MIN 20              // 红色食物最低得分
#define RED_MAX 100             // 红色食物最高得分

#endif