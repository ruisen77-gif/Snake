#include "snake.h"
#include "food.h"
#include "config.h"
#include "game.h"
#include <stdlib.h>
#include <stddef.h>

/*
 * 根据难度和累计食物数量计算移动间隔
 *
 * level：游戏难度（1~5）
 * eaten：累计吃到的食物数量
 */
int SpeedFor(int level, int eaten) {
    /* 根据难度计算初始移动间隔 */
    int ms = INITIAL_SPEED + (3 - level) * LEVEL_STEP;

    /* 根据吃到的食物数量进行加速 */
    ms -= eaten * SPEED_UP_STEP;

    /* 限制最小移动间隔 */
    if (ms < MIN_SPEED) {
        ms = MIN_SPEED;
    }
    
    return ms;
}

/*
 * 根据红色食物剩余时间计算分数
 * ms：剩余时间，单位为毫秒
 */
int RedPoints(int ms) {
    /* 红色食物已经消失 */
    if(ms <= 0) {
        return 0;
    }

    /* 最高分限制 */
    if(ms >= RED_MS) {
        return RED_MAX;
    }

    /* 最后0.1秒按最低分计算 */
    if (ms <= 100) {
        return RED_MIN;
    }
    
    /* 将毫秒转换为0.1秒单位，向上取整 */
    int ticks = (ms + 99) / 100;
    int total = (RED_MS + 99) /100;
    
    /* 根据剩余时间比例计算分数 */
    return RED_MIN + (RED_MAX - RED_MIN) * ticks / total;
}

/*
 * 初始化一局新游戏
 *
 * game：游戏结构体指针
 * mode：地图模式
 * level：游戏难度
 */
void InitGame(Game *game, MapMode mode, int level)     
{
    /* 将游戏数据全部初始化为0 */
    *game = (Game){0};
    
    /* 初始化蛇身双向链表 */
    InitSnake(&game->snake);                //初始化蛇
    
    /* 检查蛇身是否创建成功 */
    if (game->snake.head == NULL) {
        game->state = STATE_GAMEOVER;
        return ;
    }
    
    /* 初始化当前游戏地图 */
    InitMap(&game->map, mode);

    /* 将实际地图类型同步给蛇身模块 */
    game->snake.mode = game->map.mode;

    /* 计算初始移动间隔 */
    game->speed = SpeedFor(level, 0);

    /* 设置游戏难度 */
    game->difficulty = level;

    /* 设置游戏状态 */
    game->state = STATE_PLAYING;
    
    /* 生成第一个白色食物 */
    if(!GenerateFood(&game->food, &game->snake, 
                     NULL, &game->map)) {
        game->state = STATE_WIN;
    }
}    

/*
 * 更新红色食物倒计时
 *
 * elapsed：距离上一次更新经过的毫秒数
 */
void TickBonus(Game *game, unsigned elapsed) {
    /* 游戏暂停或不存在红色食物 */
    if (game->state != STATE_PLAYING ||
        game->redMs <= 0) {
        return;
    }

    /* 判断红色食物是否已经超时 */
    if (elapsed >= (unsigned)game->redMs) {
        game->redMs = 0;
    }else {
        game->redMs -= (int)elapsed;
    }
}

/*
 * 更新游戏核心逻辑
 * 每次调用让蛇移动一格
 */
void UpdateGame(Game *game) 
{
    int x, y;
    
    /* 1. 检查游戏状态 */
    if (game->state != STATE_PLAYING) {
        return ;
    }
   
    /* 2. 获取下一步蛇头坐标 */
    if (!GetNextPosition(&game->snake, &x, &y))
    {
        game->state = STATE_GAMEOVER;
        return ;
    }
    
    /* 判断下一步是否撞到障碍物 */
    if (IsObstacle(&game->map, x, y))
    {
        game->state = STATE_GAMEOVER;
        return;
    }

    /* 3. 判断是否吃到白色食物 */
    int white = (x == game->food.x && y == game->food.y);

    /* 4. 判断是否吃到红色食物 */
    int red = (game->redMs > 0 && x == game->red.x &&
               y == game->red.y);
    
    /* 5. 移动蛇身并进行碰撞检测 */
    if (!MoveSnake(&game->snake, white || red)) {
        game->state = STATE_GAMEOVER;
        return;
    }

    /* 6. 没吃到食物，结束本次更新 */
    if (!white && !red) {
        return;
    }

    /* 7. 根据食物类型进行计分 */
    if (white) {
        game->score += 10;
        game->whiteCount++;
    }else {
        game->score += RedPoints(game->redMs);
        game->redMs = 0;
    }

    /* 8. 更新累计食物数量 */
    game->eaten++;

    /* 9. 更新游戏速度 */
    game->speed = SpeedFor(game->difficulty, game->eaten);

    /* 10. 判断是否获得胜利 */
    if (game->snake.length >=
        GetAvailableCellCount(&game->map)) {
        game->state = STATE_WIN;
        return;
    }

    /* 11. 吃到红色食物时保留原有白色食物 */
    if (!white) {
        return;
    }

    /* 12. 确定是否需要避开红色食物 */
    const Food *exclude = game->redMs > 0 ? &game->red : NULL;

    /* 13. 重新生成白色食物 */
    if (!GenerateFood(&game->food, &game->snake, 
                      exclude, &game->map)) {
        /* 只剩红色食物占据的空格时，将其转换为白色食物 */
        game->food = game->red;
        game->redMs = 0;
    }

    /* 14. 判断是否满足红色食物生成条件 */
    if (game->redMs == 0 && game->whiteCount % RED_EVERY == 0) {
        /* 生成红色食物并避开白色食物 */
        if (GenerateFood(&game->red, &game->snake, 
                         &game->food, &game->map)) {
            /* 启动8秒倒计时 */
            game->redMs = RED_MS;
        }
    }
}

/*
 * 暂停或继续游戏
 */
void PauseGame(Game *game)
{
    if (game->state == STATE_PLAYING) {
        game->state = STATE_PAUSED;
    }
    else if (game->state == STATE_PAUSED) {
        game->state = STATE_PLAYING;
    }
}