#include "snake.h"
#include "food.h"
#include "config.h"
#include "game.h"
#include <stdlib.h>

//游戏初始化
void InitGame(Game *game)     
{
    if (game == NULL)
    return ;

    InitSnake(&game->snake);                //初始化蛇
    if (game->snake.head == NULL)           //内存不足，初始化失败，直接 mark GAMEOVER 让 main 处理
    {
    game->state = STATE_GAMEOVER;
    game->score = 0;
    game->speed = INITIAL_SPEED;
    game->difficulty = 1;
    return ;
    }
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
   int nx,ny;
   int eat;
   if (game == NULL || game->state != STATE_PLAYING || game->snake.head == NULL)
   return ;

    //算下一步坐标
    if (!GetNextPosition(&game->snake,&nx,&ny))
    {
        return ;
    }
    //判断蛇头下一步会不会吃到食物
    eat = (nx == game->food.x && ny == game->food.y);
    //移动蛇，grow传预判结果
    //吃到食物，grow长一格，没吃到，grow=0，正常移动
    //MoveSnake 内部已做撞墙、自撞检测，失败返回0
   if (!MoveSnake(&game->snake,eat))
   {
        Gameover(game);
        return ;
   }

   //吃到食物
   if (eat)
   {
    game->score += 10;
    //加速
    if (game->speed > MIN_SPEED)
    {
        game->speed -= SPEED_UP_STEP;
        if (game->speed < MIN_SPEED)
        {
            game->speed = MIN_SPEED;
        }
   }
   //重新生成食物，地图没有空位就结束
   if (!GenerateFood(&game->food,&game->snake))
   {
    Gameover(game);
   }
} 
}

//游戏暂停/继续切换
void PauseGame(Game *game)      
{
    if (game == NULL)
    {
        return ;
    }

    if (game->state == STATE_PLAYING)
    {
        game->state = STATE_PAUSED;
    }
    else if (game->state == STATE_PAUSED)
    {
        game->state = STATE_PLAYING;
    }
}
//游戏重新开始
void RestartGame(Game *game)
{
    if (game == NULL)
    {
        return ;
    }
    FreeSnake(&game->snake);    //先释放旧链表
    InitGame(game);
}
//游戏结束
void Gameover(Game *game)          
{
    if (game == NULL)
    {
        return ;
    }
    game->state = STATE_GAMEOVER;
}