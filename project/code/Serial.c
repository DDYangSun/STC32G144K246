#include <zf_common_headfile.h>
#include "Serial.h"
#include "PID.h"
#include "Motor.h"
#include <stdarg.h>   // 必须加这个头文件，可变参数

uint8       uart_get_data[64] = {0};                        // 串口接收数据缓冲区
uint8       fifo_get_data[64] = {0};                        // fifo 输出读出缓冲区
uint32      fifo_data_count = 0;                            // fifo 数据个数

fifo_struct uart_data_fifo = {0};

#define SERIAL_LINE_LEN     64                              // 单条命令的最大长度

// 串口可调参数表：冒号前的数据名 -> 对应的参数变量地址
typedef struct
{
    const char *Name;                                       // 数据名
    float      *Value;                                      // 参数变量地址
}serial_param_struct;

static serial_param_struct Serial_ParamList[] =
{
    {"LeftKp",      &LeftWheel_PID.Kp},                         // 左轮速度环
    {"LeftKi",      &LeftWheel_PID.Ki},
    {"LeftKd",      &LeftWheel_PID.Kd},
    {"RightKp", &RightWheel_PID.Kp},                        // 右轮速度环（当前实际运行的环）
    {"RightKi", &RightWheel_PID.Ki},
    {"RightKd", &RightWheel_PID.Kd},
    {"AngleKp", &Angle_PID.Kp},                             // 舵机角度环
    {"AngleKi", &Angle_PID.Ki},
    {"AngleKd", &Angle_PID.Kd},
    {"AngleTarget", &Angle_PID.Target},                     // 角度环目标值
    {"LeftSpeedTarget", &LeftWheel_PID.Target},                       // 左轮目标值（PID.c 中每 20ms 用它刷新 LeftWheel_PID.Target）
    {"RightSpeedTarget", &RightWheel_PID.Target},                 // 右轮目标值（PID.c 中每 20ms 用它刷新 RightWheel_PID.Target）
};

#define SERIAL_PARAM_NUM    (sizeof(Serial_ParamList) / sizeof(Serial_ParamList[0]))

void uart_rx_interrupt_handler (uint8 dat)
{
    fifo_write_buffer(&uart_data_fifo, &dat, 1);                           // 将数据写入 fifo 中
}

void UART5_Init()
{
    uart_init(UART_INDEX,UART_BAUDRATE,UART_TX_PIN,UART_RX_PIN);
    fifo_init(&uart_data_fifo, FIFO_DATA_8BIT, uart_get_data, 64);              // 初始化 fifo 挂载缓冲区
	uart_rx_interrupt(UART_INDEX, ZF_ENABLE, uart_rx_interrupt_handler);                                   // 开启 UART_INDEX 的接收中断

}

#define PRINT_BUF_LEN 128

// VOFA FireWater 发送函数，一次性发送一组PID数据
void UART_Process(void)
{
    static char buf[PRINT_BUF_LEN];                         // 放静态区，避免 128 字节占用 8051 栈
    // 格式：Kp,Ki,Error0,Actual,Target\r\n

    sprintf(buf, "%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\r\n",
            LeftWheel_PID.Kp,
            LeftWheel_PID.Ki,
            LeftWheel_PID.Error0,
            LeftWheel_PID.Actual,
            LeftWheel_PID.Target,
            LeftWheel_PID.Out);

    // sprintf(buf, "%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\r\n",
    //         RightWheel_PID.Kp,
    //         RightWheel_PID.Ki,
    //         RightWheel_PID.Error0,
    //         RightWheel_PID.Actual,
    //         RightWheel_PID.Target,
    //         RightWheel_PID.Out);
    uart_write_string(UART_INDEX, buf);

    // sprintf(buf, "%d\r\n",
    //         Encoder_RightCnt);

    // uart_write_string(UART_INDEX, buf);
}

// 将字符串转换成浮点数，成功返回 1，格式非法返回 0
static uint8 Serial_StrToFloat(const char *str, float *value)
{
    float num = 0;
    uint8 sign = 0;
    uint8 decimals = 0;
    uint8 has_digit = 0;

    while (*str == ' ' || *str == '\t')                     // 跳过数值前面的空格
        str++;

    if (*str == '+' || *str == '-')                         // 处理正负号
    {
        if (*str == '-')
            sign = 1;
        str++;
    }

    while (*str >= '0' && *str <= '9')                      // 整数部分
    {
        num = num * 10 + (*str - '0');
        has_digit = 1;
        str++;
    }

    if (*str == '.')                                        // 小数部分
    {
        str++;
        while (*str >= '0' && *str <= '9')
        {
            num = num * 10 + (*str - '0');
            decimals++;
            has_digit = 1;
            str++;
        }
    }

    while (*str == ' ' || *str == '\t')                     // 跳过数值后面的空格
        str++;

    if (*str != '\0' || has_digit == 0)                     // 存在非法字符或没有数字
        return 0;

    while (decimals--)                                      // 按小数位数还原数值
        num /= 10;

    *value = sign ? -num : num;

    return 1;
}

// 解析一个“数据名:数值”字段，例如 Kp:1.5
static void Serial_Parse_Param(char *item)
{
    char *name = item;
    char *value_str = NULL;
    char *colon = NULL;
    float value = 0;
    uint8 i = 0;
    uint8 name_len = 0;

    for (i = 0; item[i] != '\0'; i++)                       // 找到数据名与数值之间的冒号
    {
        if (item[i] == ':')
        {
            colon = &item[i];
            break;
        }
    }
    if (colon == NULL)                                      // 没有冒号，不是有效命令
        return;

    *colon = '\0';                                          // 拆分数据名和数值字符串
    value_str = colon + 1;

    while (*name == ' ' || *name == '\t')                   // 去掉数据名前面的空格
        name++;
    name_len = (uint8)strlen(name);
    while (name_len > 0 && (name[name_len - 1] == ' ' || name[name_len - 1] == '\t'))
        name[--name_len] = '\0';                            // 去掉数据名后面的空格

    for (i = 0; i < SERIAL_PARAM_NUM; i++)                  // 按数据名查找参数表
    {
        if (strcmp(name, Serial_ParamList[i].Name) == 0)
        {
            if (Serial_StrToFloat(value_str, &value))
                *Serial_ParamList[i].Value = value;         // 数值写入对应参数变量
            return;
        }
    }
}

// 解析一整行，支持用逗号分隔的多个“数据名:数值”，例如 SpeedTarget:250,AngleTarget:47
static void Serial_Parse_Line(char *line)
{
    char *item = line;
    char *comma = NULL;

    while (item != NULL)
    {
        comma = strchr(item, ',');                          // 查找字段分隔符
        if (comma != NULL)
            *comma = '\0';                                  // 截断当前字段

        Serial_Parse_Param(item);                           // 逐个字段写入参数

        item = (comma != NULL) ? (comma + 1) : NULL;        // 处理下一个字段
    }
}

void UART_ReData_Process()
{
    static char serial_line[SERIAL_LINE_LEN] = {0};         // 命令行缓冲区
    static uint8 serial_line_count = 0;                     // 命令行数据个数
    uint16 i = 0;
    uint8 dat = 0;

    fifo_data_count = fifo_used(&uart_data_fifo);           // 查看 fifo 是否有数据
    if (fifo_data_count == 0)
        return;

    // 为了防止在读取FIFO的时候，又写入FIFO，这里关闭总中断。
    interrupt_global_disable();
    fifo_read_buffer(&uart_data_fifo, fifo_get_data, &fifo_data_count, FIFO_READ_AND_CLEAN);    // 将 fifo 中数据读出并清空 fifo 挂载的缓冲
    interrupt_global_enable();

    for (i = 0; i < fifo_data_count; i++)
    {
        dat = fifo_get_data[i];

        if (dat == '\r' || dat == '\n')                     // 回车或换行表示一条命令结束
        {
            serial_line[serial_line_count] = '\0';
            if (serial_line_count != 0)
                Serial_Parse_Line(serial_line);             // 解析“数据名:数值”
            serial_line_count = 0;
        }
        else if (serial_line_count < SERIAL_LINE_LEN - 1)
        {
            serial_line[serial_line_count++] = dat;         // 缓冲区未满，继续接收
        }
        else
        {
            serial_line_count = 0;                          // 单条命令超长，丢弃
        }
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
