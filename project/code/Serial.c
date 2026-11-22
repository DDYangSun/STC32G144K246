#include <zf_common_headfile.h>
#include "Serial.h"
#include "PID.h"
#include <stdarg.h>   // 必须加这个头文件，可变参数

fifo_struct uart_data_fifo = {0};

void uart_rx_interrupt_handler (uint8 dat)
{
//    get_data = uart_read_byte(UART_INDEX);                                      // 接收数据 while 等待式 不建议在中断使用
    uart_query_byte(UART_INDEX, &dat);                                     // 接收数据 查询式 有数据会返回 TRUE 没有数据会返回 FALSE
    fifo_write_buffer(&uart_data_fifo, &dat, 1);                           // 将数据写入 fifo 中
}

void UART5_Init()
{
    uart_init(UART_INDEX,UART_BAUDRATE,UART_TX_PIN,UART_RX_PIN);
	uart_rx_interrupt(UART_INDEX, ZF_ENABLE, uart_rx_interrupt_handler);                                   // 开启 UART_INDEX 的接收中断

}

#define PRINT_BUF_LEN 128

// VOFA FireWater 发送函数，一次性发送一组PID数据
void UART_Process(void)
{
    char buf[128];
    // 格式：Kp,Ki,Error0,Actual,Target\r\n
    sprintf(buf, "%.3f,%.3f,%.3f,%.3f,%.3f\r\n",
            LeftWheel_PID.Kp,
            LeftWheel_PID.Ki,
            LeftWheel_PID.Error0,
            LeftWheel_PID.Actual,
            LeftWheel_PID.Target);
    uart_write_string(UART_INDEX, buf);
}

uint16 Pow(uint16 x,uint16 y)
{
    uint16 i = 0,Temp = 1;
    for (i = 0;i < y;i++)
    {
        Temp *= x;
    }

    return Temp;
}

void Change_LeftKp(float Kp_After)
{
    LeftWheel_PID.Kp = Kp_After;
}

void Change_LeftKi(float Ki_After)
{
    LeftWheel_PID.Ki = Ki_After;
}

void Change_LeftKd(float Kd_After)
{
    LeftWheel_PID.Kd = Kd_After;
}

uint8       uart_get_data[64] = {0};                        // 串口接收数据缓冲区
uint8       fifo_get_data[64] = {0};                        // fifo 输出读出缓冲区
uint32      fifo_data_count = 0;                            // fifo 数据个数
void UART_ReData_Process()
{
        uint16 re_count = 0,integer_count = 0,decimal_count = 0,Point_Pos = 3,_n_Point = 0;
        uint16 re_integer = 0,re_decimal = 0;
        uint8 re_state = 0;
        uint8 i = 0;
        float Num = 0;

        fifo_data_count = fifo_used(&uart_data_fifo);                           // 查看 fifo 是否有数据
        if(fifo_data_count != 0)                                                // 读取到数据了
        {
            // 为了防止在读取FIFO的时候，又写入FIFO，这里关闭总中断。
            interrupt_global_disable();
            fifo_read_buffer(&uart_data_fifo, fifo_get_data, &fifo_data_count, FIFO_READ_AND_CLEAN);    // 将 fifo 中数据读出并清空 fifo 挂载的缓冲
            interrupt_global_enable();

                switch (re_state)
                {
                case 0:
                    if (fifo_get_data[0] == 'K' && fifo_get_data[1] == 'p')
                        re_state = 1;
                    if (fifo_get_data[0] == 'K' && fifo_get_data[1] == 'i')
                        re_state = 1;
                    if (fifo_get_data[0] == 'K' && fifo_get_data[1] == 'd')
                        re_state = 1;
                break;

                case 1:             //Kp102.45
                        //找到小数点的位置
                        for (Point_Pos = 3;Point_Pos < fifo_data_count - 3;Point_Pos++)
                        {
                            if (fifo_get_data[Point_Pos] == '.')
                                break;
                        }

                        //找到\n的位置
                        for (_n_Point = 2;_n_Point < fifo_data_count - 2;_n_Point++)
                        {
                            if (fifo_get_data[_n_Point] == '\n')
                                break;
                        }

                        if (_n_Point > Point_Pos)
                        {
                            for (i = 0;i < Point_Pos - 2;i++)
                            {
                                re_integer += (fifo_get_data[2 + i] - '0') * Pow(10,Point_Pos - 3 - i);
                            }

                            for (i = 0;i < fifo_data_count - Point_Pos - 1;i++)
                            {
                                re_decimal += (fifo_get_data[Point_Pos + 1 + i] - '0') * Pow(10,fifo_data_count - Point_Pos - 2 - i);
                            }

                            Num = (float)re_integer + ((float)re_decimal / pow(10,fifo_data_count - Point_Pos - 1));

                            if (fifo_get_data[1] == 'p')
                                Change_LeftKp(Num);
                            if (fifo_get_data[1] == 'i')
                                Change_LeftKi(Num);
                            if (fifo_get_data[1] == 'd')
                                Change_LeftKd(Num);
                        }
                break;
                }
            // uart_write_string(UART_INDEX, "UART get data:");                     // 输出测试信息
            // uart_write_buffer(UART_INDEX, fifo_get_data, (uint16)fifo_data_count);       // 将读取到的数据发送出去
            // uart_write_string(UART_INDEX, "\r\n");                               // 输出测试信息
        }

}



// void UART_Process()
// {
//     u_printf(UART_INDEX,"Kp:%f,Ki:%f,Error0:%f,Actual:%f,Target:%f",
//         LeftWheel_PID.Kp,
//         LeftWheel_PID.Ki,
//         LeftWheel_PID.Error0,
//         LeftWheel_PID.Actual,
//         LeftWheel_PID.Target);
// }

