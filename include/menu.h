#ifndef MENU_H
#define MENU_H

#include "input.h"

typedef enum 
{
    MENU_START, //主菜单界面
    MENU_RANK,  //排行榜界面
    MENU_EXIT   //退出菜单
}MenuState;

void MenuInit(MenuState *State);                        //初始化菜单
void MenuRender(MenuState State);                       //绘制菜单
void MenuHandleInput(MenuState *State,InputKey key);    //输入处理菜单
int MenuIsConfirmed(void);                              //是否按下了确认
void MenuClearConfirmed(void);                          //清空确认标志

#endif
