#ifndef __KEY_H__
#define __KEY_H__

#define KEY_REPEAT_DELAY    50          //按住 50*10ms = 500ms 后开始连发
#define KEY_REPEAT_PERIOD   5           //连发间隔 5*10ms = 50ms

extern uint8 Key_Slow;
extern int8 Motor_Temp;

void Key_Init();
void Key_Process();

#endif