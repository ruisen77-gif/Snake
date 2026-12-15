#include "snake.h"
#include "food.h"
#include "map.h"
#include "config.h"
#include "game.h"
#include <stdlib.h>

//游戏初始化
void InitGame(Game *game)     
{
    InitSnake(&game->snake);                //初始化蛇
    GenerateFood(&game->food,&game->snake); //生成食物

    //统一配置参数
    game->score = 0;
    game->speed = INITIAL_SPEED;
    game->difficulty = 1;
    game->state = STATE_PLAYING;
}    

//游戏的每帧更新
void UpdateGame(Game *game) 
{
    if (game->state != STATE_PLAYING)
    {
        return;
    }
    //1蛇向前一步
    MoveSnake(&game->snake);
    //取出蛇头坐标
    int snakeHeadX = game->snake.head->x;
    int snakeHeadY = game->snake.head->y;

    //2碰撞检测:撞墙或者撞到自己
    int hitWall = CheckWallCollision(snakeHeadX,snakeHeadY);
    int hitSelf = CheckSelfollision(&game->snake);
    if (hitWall || hitSelf)
    {
        Gameover(game);
        return;
    }

    //3判断吃到食物
    if (snakeHeadX == game->food.x && snakeHeadY == game->food.y)
    {
        GrowSnake(&game->snake);
        game->score += 10;
    }
} 

//游戏暂停/继续切换
void PauseGame(Game *game)      
{
    if (game->state == STATE_PLAYING)
    {
        game->state = STATE_PAUSED;
    }
    else if (game->state == STATE_PAUSED)
    {
        game->state == STATE_PLAYING;
    }
}
//游戏重新开始
void RestartGame(Game *game)
{
    FreeSnake(&game->snake);
    InitGame(game);
}
//游戏结束
void Gameover(Game *game)          
{
    game->state = STATE_GAMEOVER;
}