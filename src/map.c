#include <stdio.h>

#include "map.h"
#include "config.h"
#include <windows.h>  // Windows 控制台颜色控制


/*
 * 设置控制台文字颜色
 *
 * color：控制台颜色属性
 * 使用 Windows API 修改当前输出颜色
 */
static void SetColor(WORD color)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    SetConsoleTextAttribute(hConsole, color);
}

/*
 * 绘制游戏地图
 *
 * snake：蛇身链表
 * food：食物坐标
 * score：当前分数
 */
void DrawMap(const Snake *snake, const Food *food, int score) {
    int x, y;

    /*
     * 创建临时二维地图
     * 每个数组元素代表地图中的一个格子
     */
    char map[MAP_HEIGHT][MAP_WIDTH];

    /*
     * 第一步：初始化地图
     * 将所有格子设置为空格
     */
    for(y = 0; y < MAP_HEIGHT; y++) {
        for(x=0; x < MAP_WIDTH; x++) {
            map[y][x] = ' ';
        }
    }

    /*
     * 第二步：绘制蛇身
     * 从蛇头开始遍历双向链表
     */
    if(snake != NULL) {
        const SnakeNode *current = snake->head;
        
        while(current != NULL) {
            /*
             * 检查蛇身坐标是否在地图范围内
             * 防止数组越界
             */
            if (current->x >= 0 &&
                current->x < MAP_WIDTH &&
                current->y >= 0 &&
                current->y < MAP_HEIGHT) {
                    /* 蛇头使用 O，其他身体节点使用 o */
                    if(current == snake->head) {
                        map[current->y][current->x] = 'H';
                    } else {
                        map[current->y][current->x] = 'B';
                    }
            }

            /* 移动到下一个蛇身节点 */
            current = current->next;
        }
    }

    /*
     * 第三步：绘制食物
     */
    if(food != NULL) {
        /* 检查食物坐标是否合法 */
        if (food->x >= 0 && food->x < MAP_WIDTH &&
            food->y >= 0 && food->y < MAP_HEIGHT)
        {
            map[food->y][food->x] = '*';
        }
    }

    /*
     * 第四步：绘制地图顶部边框
     */
    printf("\n+");
    for(x = 0; x < MAP_WIDTH; x++) {
        printf("-");
    }
    printf("+\n");

    /*
     * 第五步：逐行输出地图内容
     */
    
for (y = 0; y < MAP_HEIGHT; y++)
{
    /* 白色地图左边框 */
    SetColor(FOREGROUND_RED | FOREGROUND_GREEN |
             FOREGROUND_BLUE | FOREGROUND_INTENSITY);

    printf("|");

    for (x = 0; x < MAP_WIDTH; x++)
    {
        /* 根据地图字符设置不同颜色 */
        switch (map[y][x])
        {
            case 'H':
                /* 蛇头：亮绿色 */
                SetColor(FOREGROUND_GREEN |
                         FOREGROUND_INTENSITY);
                printf("O");
                break;

            case 'B':
                /* 蛇身：普通绿色 */
                SetColor(FOREGROUND_GREEN);
                printf("o");
                break;

            case '*':
                /* 食物：亮红色 */
                SetColor(FOREGROUND_RED |
                         FOREGROUND_INTENSITY);
                printf("*");
                break;

            default:
                /* 空地：白色 */
                SetColor(FOREGROUND_RED |
                         FOREGROUND_GREEN |
                         FOREGROUND_BLUE);
                printf(" ");
                break;
        }
    }

    /* 恢复白色，绘制右边框 */
    SetColor(FOREGROUND_RED | FOREGROUND_GREEN |
             FOREGROUND_BLUE | FOREGROUND_INTENSITY);

    printf("|\n");
}

/* 恢复默认颜色 */
SetColor(FOREGROUND_RED | FOREGROUND_GREEN |
         FOREGROUND_BLUE);

    /*
     * 第六步：绘制地图底部边框
     */
    printf("+");
    for (x = 0; x < MAP_WIDTH; x++)
    {
        printf("-");
    }
    printf("+\n");

    /* 显示当前分数 */
    printf("Score: %d\n", score);
}