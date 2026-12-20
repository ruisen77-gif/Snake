#ifndef SNAKE_H
#define SNAKE_H
#include "map.h"

/* 蛇身节点 */
typedef struct SnakeNode{
    int x;
    int y;
    struct SnakeNode* next;
    struct SnakeNode* prev;
} SnakeNode;

/* 蛇的数据结构 */
typedef struct {
    SnakeNode *head; // 蛇头
    SnakeNode *tail; // 蛇尾
    int length;      //当前长度
    int direction;   //当前方向
    MapMode mode;    // 当前地图模式
} Snake;

/* 移动方向 */
enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

/* 函数声明 */
void InitSnake(Snake *snake);
void FreeSnake(Snake *snake);
/* 计算蛇头下一步的坐标，不实际移动蛇 */
int GetNextPosition(const Snake *snake, int *nextX, int *nextY);
int MoveSnake(Snake *snake, int grow);
void ChangeDirection(Snake *snake, int newDirection);
int CheckSelfCollision(Snake *snake);
int CheckWallCollision(Snake *snake);

#endif