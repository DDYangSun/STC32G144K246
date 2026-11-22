#include "zf_common_headfile.h"
#include "Key.h"
#include "Servo.h"
#include "PID.h"
#include "Image.h"
#include "Motor.h"
#include "Element.h"

/*
    蓝桥杯大弟子来也！！！！
*/

#define Key_1               IO_PB0
#define Key_2               IO_PB1
#define Key_3               IO_PB2
#define Key_4               IO_PB3
#define Key_5               IO_PB4

uint8 Key_Slow = 0;                 //按键缓速

uint8 Key_Value = 0,Key_Old = 0;
uint8 Key_Down = 0,Key_Up = 0;

void Key_Init()
{
    gpio_init(Key_1,GPI,1,GPI_PULL_UP);
    gpio_init(Key_2,GPI,1,GPI_PULL_UP);
    gpio_init(Key_3,GPI,1,GPI_PULL_UP);
    gpio_init(Key_4,GPI,1,GPI_PULL_UP);
    gpio_init(Key_5,GPI,1,GPI_PULL_UP);
}

uint8 Key_Read()
{
    uint8 Key_Temp = 0x00;

    if (gpio_get_level(Key_1) == 0)
        Key_Temp = 1;
    if (gpio_get_level(Key_2) == 0)
        Key_Temp = 2;
    if (gpio_get_level(Key_3) == 0)
        Key_Temp = 3;
    if (gpio_get_level(Key_4) == 0)
        Key_Temp = 4;
    if (gpio_get_level(Key_5) == 0)
        Key_Temp = 5;

    return Key_Temp;
}

void Key_Action(uint8 Key_Act)
{
    if (Key_Act == 1)
    {
        LeftWheel_PID.Kp += 1;
        if (LeftWheel_PID.Kp <= 0)      LeftWheel_PID.Kp = 0;    
        //Motor_Temp += 5;
        //Angle_PID.Kd += 1;
    }

    if (Key_Act == 2)
    {
        LeftWheel_PID.Kp -= 1;
        if (LeftWheel_PID.Kp <= 0)      LeftWheel_PID.Kp = 0;    
        //Motor_Temp -= 5;
        //Angle_PID.Kd -= 1;
    }

    if (Key_Act == 3)
    {
        // //Angle_PID.Kp += 0.1;
        // //Motor_Temp += 1;
        LeftWheel_PID.Kp += 0.1;
        if (LeftWheel_PID.Ki <= 0)      LeftWheel_PID.Ki = 0;    
        // K_Threshold += 10;
    }

    if (Key_Act == 4)
    {
        LeftWheel_PID.Ki += 0.1;
        if (LeftWheel_PID.Ki <= 0)      LeftWheel_PID.Ki = 0;    
        TFT_State = !TFT_State;
    }

    if (Key_Act == 5)
    {
        LeftPID_Target += 100;
        RightPID_Target += 100;
        PID_Init(&LeftWheel_PID);
        PID_Init(&RightWheel_PID);
    }
}

void Key_Process()
{
    static uint8 Key_RepeatCnt = 0;     //按住计时，用来做连发
    uint8 Key_Act = 0;

    if (Key_Slow != 0)      return;
    Key_Slow = 1;

    Key_Value = Key_Read();
    Key_Down = Key_Value & (Key_Value ^ Key_Old);                   //任何数异或0都为自己，因此括号内得到自己，“与”上自己或者对0“取反”（1111 1111）也为自己，有没有~纯看Key_Value的值
    Key_Up = ~Key_Value & (Key_Value ^ Key_Old);
    Key_Old = Key_Value;

    if (Key_Down != 0)              //刚按下：立刻响应一次
    {
        Key_Act = Key_Down;
        Key_RepeatCnt = 0;
    }
    else if (Key_Value != 0)        //一直按着：超过延时后连发
    {
        if (Key_RepeatCnt < 255)    Key_RepeatCnt++;

        if (Key_RepeatCnt >= KEY_REPEAT_DELAY)
        {
            Key_RepeatCnt = KEY_REPEAT_DELAY - KEY_REPEAT_PERIOD;
            Key_Act = Key_Value;
        }
    }
    else                            //松开
    {
        Key_RepeatCnt = 0;
    }

    Key_Action(Key_Act);
}
