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
 * 移动蛇
 * grow = 0：普通移动
 * grow = 1：吃到食物
 *
 * 返回 1：移动成功
 * 返回 0：碰撞或内存分配失败
 */
int MoveSnake(Snake *snake, int grow)
{
    int newX;
    int newY;
    int oldLength;
    SnakeNode *current;

    if (snake == NULL || snake->head == NULL)
        return 0;

    /* 计算下一步蛇头坐标 */
    newX = snake->head->x;
    newY = snake->head->y;

    switch (snake->direction)
    {
        case UP:
            newY--;
            break;

        case DOWN:
            newY++;
            break;

        case LEFT:
            newX--;
            break;

        case RIGHT:
            newX++;
            break;

        default:
            return 0;
    }

    /* 检查是否撞墙 */
    if (newX < 0 || newX >= MAP_WIDTH ||
        newY < 0 || newY >= MAP_HEIGHT)
    {
        return 0;
    }

    /* 检查是否撞到自己的身体 */
    current = snake->head;

    while (current != NULL)
    {
        /* 普通移动时，旧蛇尾会离开原位置 */
        if (!grow && current == snake->tail)
        {
            break;
        }

        if (current->x == newX && current->y == newY)
        {
            return 0;
        }

        current = current->next;
    }

    /* 插入新的蛇头 */
    oldLength = snake->length;

    InsertHead(snake, newX, newY);

    /* 检查内存分配是否成功 */
    if (snake->length == oldLength)
        return 0;

    /* 普通移动才删除蛇尾 */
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