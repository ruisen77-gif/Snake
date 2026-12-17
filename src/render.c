#include "render.h"
#include "config.h"
#include "snake.h"
#include "food.h"
#include <stdio.h>
#include <stdlib.h>

void RenderGame(const Game *game)
{
    // 清空控制台，刷新画面（Windows 环境）
    system("cls");

    // 如果游戏结束，单独处理结束画面
    if (game->state == STATE_GAMEOVER)
    {
        // 垂直居中
        for (int y = 0; y < MAP_HEIGHT / 2; y++)
        {
            printf("\n");
        }
        int offset = (MAP_WIDTH - 9) / 2;
        for (int i = 0; i < offset; i++)
        {
            printf(" ");
        }
        printf("GAME OVER\n");
        return;
    }

    // 游戏正常运行，绘制地图
    for (int y = 0; y < MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAP_WIDTH; x++)
        {
            // 判断当前位置是否是蛇头
            // ★修改：先判 head 非空，防止蛇未初始化/已释放时访问空指针
            if (game->snake.head != NULL &&
                game->snake.head->x == x && game->snake.head->y == y)
            {
                printf(SNAKE_HEAD);   // 宏值 "O"，与 map.c 一致
                continue;
            }

            // 判断当前位置是否属于蛇身体
            int isBody = 0;
            // head 为空时 cur 直接置 NULL，不访问 head->next
            // 从蛇头下一个节点开始遍历蛇链表
            SnakeNode *cur = (game->snake.head != NULL) ? game->snake.head->next : NULL;
            while (cur != NULL)
            {
                if (cur->x == x && cur->y == y)
                {
                    isBody = 1;
                    break;
                }
                cur = cur->next;
            }
            if (isBody)
            {
                printf(SNAKE_BODY);   
                continue;
            }

            // 判断当前位置是否是食物
            if (game->food.x == x && game->food.y == y)
            {
                printf(FOOD_CHAR);    
                continue;
            }

            // 都不是，输出空地
            printf(EMPTY_CHAR);       
        // 一行绘制完成，换行
        printf("\n");
    }

    // 打印底部提示信息：分数 + 游戏状态
    printf("Score: %d\n", game->score);
    if (game->state == STATE_PLAYING)
        printf("Playing");
    else if (game->state == STATE_PAUSED)
        printf("Paused");
    printf("\n");
}
}