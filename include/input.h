#ifndef INPUT_H
#define INPUT_H
#include <windows.h>

    //用枚举统一标识所有输入按键
    typedef enum 
    {
        INPUT_NONE,      //没有任何按键按下
        INPUT_UP,        //方向向上
        INPUT_DOWN,      //方向向下
        INPUT_LEFT,      //方向向左
        INPUT_RIGHT,     //方向向右
        INPUT_PAUSE,     //空格键，暂停/继续游戏
        INPUT_CONFIRM ,  //回车键，确认选择或新增
        INPUT_ZOOM_IN,    // 放大
        INPUT_ZOOM_OUT,   // 缩小
        INPUT_AUTO,       // 自动缩放
        INPUT_SOUND,    // F5 音效开关
        INPUT_EXIT,      //ESC键，退出游戏
        INPUT_LEVEL_1,   // 数字键 1：第一档速度
        INPUT_LEVEL_2,   // 数字键 2：第二档速度
        INPUT_LEVEL_3,   // 数字键 3：第三档速度
        INPUT_LEVEL_4,   // 数字键 4：第四档速度
        INPUT_LEVEL_5    // 数字键 5：第五档速度
    }  InputKey;

    // 鼠标事件类型
    typedef enum
    {
        MOUSE_NONE,       // 没有鼠标事件
        MOUSE_LEFT_CLICK, // 鼠标左键点击
        MOUSE_RIGHT_CLICK // 鼠标右键点击
    } MouseEventType;

    // 鼠标输入信息
    typedef struct
    {
        MouseEventType type; // 鼠标事件类型
        SHORT x;              // 控制台列坐标
        SHORT y;              // 控制台行坐标
    } MouseInput;

/*
 * 判断游戏窗口是否处于前台
 *
 * 返回1：允许接收游戏输入
 * 返回0：游戏窗口失去焦点
 */
int IsGameWindowActive(void);    

InputKey GetInput(void);

// 获取鼠标输入
// 有鼠标点击时返回 TRUE，并通过 mouse 保存事件和控制台坐标
// 没有新点击或参数为空时返回 FALSE
BOOL GetMouseInput(MouseInput *mouse);
#endif
