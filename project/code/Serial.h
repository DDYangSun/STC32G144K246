#ifndef __SERIAL_H__
#define __SERIAL_H__

#define UART_INDEX              ( UART_5   )                // 默认 UART_5
#define UART_BAUDRATE           ( 115200 )                  // 默认 115200
#define UART_TX_PIN             ( UART5_TX_P05 )            // 默认 UART5_TX_P05
#define UART_RX_PIN             ( UART5_RX_P04 )            // 默认 UART5_RX_P04

void UART5_Init(void);
void UART_Process(void);
void UART_ReData_Process(void);

#endif