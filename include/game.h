#ifndef GAME_H
#define GAME_H

#include "snake.h"
#include "food.h"
#include "map.h"

/* ================= 游戏状态 ================= */

//游戏的全部状态
typedef enum {
    STATE_MENU,         //游戏菜单
    STATE_PLAYING,      //游戏进行中
    STATE_PAUSED,       //游戏暂停
    STATE_GAMEOVER,     //游戏结束
    STATE_WIN,          //游戏胜利
    STATE_RANK          //游戏排行榜
}GameState;

//游戏的数据
typedef struct {
    GameMap map;        //当前游戏地图
    Snake snake;        //蛇
    Food food;          //白色普通食物
    Food red;           //红色特殊食物
    int redMs;          //红色食物剩余时间（毫秒）
    int whiteCount;     //累计吃到的白色食物数量
    int eaten;          //累计吃到的全部食物数量
    GameState state;    //当前状态
    int score;          //分数
    int speed;          //当前移动间隔（毫秒）
    int difficulty;     //当前难度（1~5）
}Game;

/* ================= 函数声明 ================= */

/* 根据难度和累计食物数量计算移动间隔 */
int SpeedFor(int level, int eaten);

/* 根据红色食物剩余时间计算得分 */
int RedPoints(int ms);

/* 初始化游戏 */
void InitGame(Game *game, MapMode mode, int level);

/* 更新红色食物倒计时 */
void TickBonus(Game *game, unsigned elapsed);

/* 更新游戏逻辑 */
void UpdateGame(Game *game);

/* 暂停或继续游戏 */
void PauseGame(Game *game);  

#endif
