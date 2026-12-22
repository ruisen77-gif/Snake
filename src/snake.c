#include <stdio.h>
#include <stdlib.h>

#include "snake.h"
#include "config.h"

/*
 * 初始化蛇
 * 创建指定数量的蛇身节点
 */
void InitSnake(Snake *snake) {
    int i;
    SnakeNode *node;

    /* 初始化为空链表 */
    snake->head = NULL;
    snake->tail = NULL;
    snake->length = 0;
    snake->direction = RIGHT;
    snake->mode = CLASSIC;  // 默认使用经典地图

    /* 创建初始蛇身 */
    for(i = 0; i < INITIAL_SNAKE_LENGTH; i++) {
        node = (SnakeNode *)malloc(sizeof(SnakeNode));

        if(node == NULL) {
            printf("Memory allocation failed!\n");
            FreeSnake(snake);
            return;
        }

        node->x = MAP_WIDTH / 2 - i;
        node->y = MAP_HEIGHT /2;

        node->prev = snake->tail;
        node->next = NULL;

        if(snake->tail != NULL) {
            snake->tail->next = node;
        }else {
            snake->head = node;
        }

        snake->tail = node;
        snake->length++;
    }
}

/*
 * 释放蛇身链表
 */
void FreeSnake(Snake *snake) {
    SnakeNode *current = snake->head;
    SnakeNode *temp;

    while(current != NULL) {
        temp = current->next;
        free(current);
        current = temp;
    }

    snake->head = NULL;
    snake->tail = NULL;
    snake->length = 0;
}

/*
 * 删除蛇尾
 */
static void RemoveTail(Snake *snake) {
    SnakeNode *oldTail;

    if(snake->tail == NULL) {
        return;
    }

    oldTail = snake->tail;

    snake->tail = oldTail->prev;

    if(snake->tail != NULL) {
        snake->tail->next = NULL;
    }else {
        snake->head = NULL;
    }

    free(oldTail);
    snake->length--;
}

/*
 * 在蛇头插入新节点
 */
static void InsertHead(Snake *snake, int x, int y) {
    SnakeNode *newhead;

    newhead = (SnakeNode *)malloc(sizeof(SnakeNode));

    if (newhead == NULL) {
        return;
    }

    newhead->x = x;
    newhead->y = y;

    newhead->prev = NULL;
    newhead->next = snake->head;

    if (snake->head != NULL) {
        snake->head->prev = newhead;
    } else {
        snake->tail = newhead;
    }

    snake->head = newhead;
    snake->length++;
}

/*
 * 功能：计算蛇头下一步的位置
 *
 * 参数：
 * snake：当前蛇身信息，只读取，不修改
 * nextX：用于保存下一步横坐标
 * nextY：用于保存下一步纵坐标
 *
 * 返回值：
 * 1：计算成功
 * 0：参数无效或方向异常
 */
int GetNextPosition(const Snake *snake, int *nextX, int *nextY) {
    /* 检查指针是否合法，防止访问空指针 */
    if (snake == NULL || snake->head == NULL ||
        nextX == NULL || nextY == NULL) {
        return 0;
    }

    /* 获取当前蛇头坐标 */
    *nextX = snake->head->x;
    *nextY = snake->head->y;

    /* 根据当前移动方向计算下一步坐标 */
    switch (snake->direction) {
        case UP:
            (*nextY)--;  // 向上移动，纵坐标减1
            break;

        case DOWN:
            (*nextY)++;  // 向下移动，纵坐标加1
            break;

        case LEFT:
            (*nextX)--;  // 向左移动，横坐标减1
            break;

        case RIGHT:
            (*nextX)++;  // 向右移动，横坐标加1
            break;

        default:
            return 0;    // 移动方向异常
    }
    /* 穿墙模式下进行坐标转换 */
    if(snake->mode != CLASSIC) {
        WrapPosition(nextX, nextY);
    }
    
    return 1;
}

/*
 * 功能：安全移动蛇
 * grow = 0：普通移动
 * grow = 1：吃到食物，蛇身增长
 *
 * 返回1表示移动成功，返回0表示移动失败
 */
int MoveSnake(Snake *snake, int grow)
{
    int newX;
    int newY;
    int oldLength;
    SnakeNode *current;

    /* 调用独立函数，计算下一步蛇头坐标 */
    if(!GetNextPosition(snake, &newX, &newY)) {
        return 0;
    }
    
    /* 检查下一步是否撞墙 */
    if (newX < 0 || newX >= MAP_WIDTH ||
        newY < 0 || newY >= MAP_HEIGHT) {
        return 0;
    }
    
    /* 检查是否撞到自己的身体 */
    current = snake->head;

    while (current != NULL) {
        /* 普通移动时，旧蛇尾会离开原位置 */
        if (!grow && current == snake->tail)
        {
            break;
        }
        
        /* 下一步坐标与蛇身重合，发生碰撞 */
        if (current->x == newX && current->y == newY) {
            return 0;
        }

        current = current->next;
    }

    /* 保存原长度，用于判断头插操作是否成功 */
    oldLength = snake->length;

    /* 在链表头部插入新的蛇头 */
    InsertHead(snake, newX, newY);

    /* 防止内存申请失败后误删蛇尾 */
    if (snake->length == oldLength)
    {
        return 0;
    }

    /* 普通移动删除蛇尾，增长时保留蛇尾 */
    if (!grow)
    {
        RemoveTail(snake);
    }

    return 1;
}

/*
 * 改变蛇的移动方向
 * 禁止直接反向移动
 */
void ChangeDirection(Snake *snake, int newDirection) {
    if(snake == NULL || snake->head == NULL) {
        return;
    }

    /* 禁止直接反向 */
    if (snake->direction == UP && newDirection == DOWN)
        return;
    if (snake->direction == DOWN && newDirection == UP)
        return;
    if (snake->direction == LEFT && newDirection == RIGHT)
        return;
    if (snake->direction == RIGHT && newDirection == LEFT)
        return;
    
    /* 设置新方向 */
    snake->direction = newDirection;
}

/*
 * 检查蛇头是否撞墙
 * 返回 1：发生碰撞
 * 返回 0：没有碰撞
 */
int CheckWallCollision(Snake *snake)
{
    if (snake == NULL || snake->head == NULL)
        return 0;

    if (snake->head->x < 0 ||
        snake->head->x >= MAP_WIDTH ||
        snake->head->y < 0 ||
        snake->head->y >= MAP_HEIGHT)
    {
        return 1;
    }

    return 0;
}

/*
 * 检查蛇头是否撞到自己的身体
 */
int CheckSelfCollision(Snake *snake) {
    SnakeNode *current;

    if (snake == NULL || snake->head == NULL)
        return 0;

    current = snake->head->next;

    while(current != NULL) {
        if(current->x == snake->head->x &&
           current->y == snake->head->y) {
            return 1; // 碰撞
        }

        current = current->next;
    }

    return 0; // 没有碰撞
}