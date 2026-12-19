#ifndef INPUT_H
#define INPUT_H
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
        INPUT_EXIT       //ESC键，退出游戏
    }  InputKey;

InputKey GetInput(void);
#endif
