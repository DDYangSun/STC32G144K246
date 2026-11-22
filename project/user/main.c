#include "zf_common_headfile.h"
#include "HardwareConfig.h"
#include "Image.h"
#include "Servo.h"
#include "Key.h"
#include "Serial.h"
#include "Element.h"

uint8 i = 0;
void main(void)
{
    clock_init(SYSTEM_CLOCK_96M);                   // 时钟配置及系统初始化<务必保留>
    debug_init();                                   // 调试串口信息初始化
    Hardware_Init();
    Servo_Ctrl_Angle(95);
    TFT_State = 0;                                  //控制是否显示图像
    while(1)
    {
        //printf("Speed:%d,%d\n",1000,123);
        // Circular_Process();
        UART_Process();
        UART_ReData_Process();
        Key_Process();                              //按键控制
        TFT_ShowFPS();                              //TFT显示帧率
        //TFT_ShowData();                             //TFT显示其他数据

        if (mt9v03x_finish_flag)
        {
            Image_Process();                        //图像处理
            // Servo_Process();                        //角度环
            
            mt9v03x_finish_flag = 0;
            FPS++;
        }
    }
}

