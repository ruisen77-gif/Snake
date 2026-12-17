#ifndef GAME_H
#define GAME_H

#include "snake.h"
#include "food.h"

#define SNAKE_HEAD "0"
#define SNAKE_BODY "O"
#define FOOD_CHAR "*"
#define EMPTY_CHAR " "

//游戏的全部状态
    typedef enum {
        STATE_MENU,         //游戏菜单
        STATE_PLAYING,      //游戏进行中
        STATE_PAUSED,       //游戏暂停
        STATE_GAMEOVER,     //游戏结束
        STATE_RANK          //游戏排行榜
    }GameState;

//游戏的数据
    typedef struct {
        Snake snake;        //蛇
        Food food;          //食物
        GameState state;    //当前状态
        int score;          //分数
        int speed;          //速度
        int difficulty;     //难度
    }Game;

void InitGame(Game *game);          //游戏初始化
void UpdateGame(Game *game);        //游戏的每帧更新
void PauseGame(Game *game);         //游戏暂停
void RestartGame(Game *game);       //游戏重新开始
void Gameover(Game *game);          //游戏结束
#endif
