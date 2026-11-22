#ifndef __PID_H
#define __PID_H

typedef struct {		//定义PID结构体变量类型
	float Target;		//目标值，由用户设定
	float Actual;		//实际值，从传感器读取
	float Out;			//输出值，作用于执行器
	
	float Kp;			//比例项权重
	float Ki;			//积分项权重
	float Kd;			//微分项权重
	
	float Error0;		//本次误差
	float Error1;		//上次误差
	float ErrorInt;		//误差积分
	
	float OutMax;		//输出限幅的最大值
	float OutMin;		//输出限幅的最小值
} PID_t;

typedef struct {		//定义PID结构体变量类型
	float Target;		//目标值，由用户设定
	float Actual;		//实际值，从传感器读取
	float Delta_Out;	
	float Out;			//输出值，作用于执行器
	
	float Kp;			//比例项权重
	float Ki;			//积分项权重
	float Kd;			//微分项权重
	
	float Error0;		//本次误差
	float Error1;		//上次误差
	float Error2;		//前两次误差
	
	float OutMax;		//输出限幅的最大值
	float OutMin;		//输出限幅的最小值
} PID_Inc;

void PID_Init(PID_t *p);
void PID_Update(PID_t *p,uint8 PID_Select);
void Angle_PID_Process();
void LeftWheel_PID_Process();
void RightWheel_PID_Process();

extern PID_t Angle_PID;
extern PID_Inc LeftWheel_PID,RightWheel_PID;
extern float LeftPID_Target,RightPID_Target;

#endif
