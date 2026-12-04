#include "zf_common_headfile.h"
#include "PID.h"
#include "Servo.h"
#include "Image.h"
#include "Motor.h"
#include <STDLIB.H>

//调PID其实只需要改Target,Actual,Kp,Ki,Kd即可
uint16 AverageX = 0;

/**
  * 函    数：PID初始化
  * 参    数：p 指定结构体的地址
  * 返 回 值：无
  */
void PID_Init(PID_t *p)
{
	/*把PID表示状态的参数清零，避免之前遗留的参数对本次启动造成影响*/
	p->Actual = 0;
	p->Out = 0;
	p->Error0 = 0;
	p->Error1 = 0;
	p->ErrorInt = 0;
}

//位置式PID
void PID_Pos(PID_t *p)
{
	p->Error1 = p->Error0;					//获取上次误差
	p->Error0 = p->Target - p->Actual;		//获取本次误差，目标值减实际值，即为误差值
	
	if (p->Ki != 0)				//如果Ki不为0
	{
		p->ErrorInt += p->Error0;	//进行误差积分
	}
	else							//否则
	{
		p->ErrorInt = 0;			//误差积分直接归0
	}
	
	p->Out = p->Kp * p->Error0
		+ p->Ki * p->ErrorInt
		+ p->Kd * (p->Error0 - p->Error1);
	
	/*输出限幅*/
	if (p->Out > p->OutMax) {p->Out = p->OutMax;}
	if (p->Out < p->OutMin) {p->Out = p->OutMin;}
}

//增量式PID
void PID_Increase(PID_Inc *p)
{
	p->Error2 = p->Error1;
	p->Error1 = p->Error0;
	p->Error0 = p->Target - p->Actual;
	
	p->Delta_Out = p->Kp * (p->Error0 - p->Error1) + p->Ki * p->Error0;
	
	p->Out += p->Delta_Out;

	/*输出限幅*/
	if (p->Out > p->OutMax) {p->Out = p->OutMax;}
	if (p->Out < p->OutMin) {p->Out = p->OutMin;}
}


// -----------------------------------------舵机角度环-----------------------------------------------------
PID_t Angle_PID = 
{
	GrayImage_Wide / 2,		//目标值，由用户设定
	0,						//实际值，从传感器读取
	0,						//输出值，作用于执行器
	
	1.3,						//比例项权重
	0,						//积分项权重
	2,						//微分项权重
	
	0,						//本次误差
	0,						//上次误差
	0,						//误差积分
	
	18,						//输出限幅的最大值
	-18,					//输出限幅的最小值
};

#define Middle_PointNum			10

uint16 Middle_AverageX(int16 MiddleLinePoint[PointNum][2])
{
	uint8 i = 0;
	uint8 PointPercent[Middle_PointNum] = {50,40,35,30,25,20,15,13,10,20};		//每个数的权重
	uint16 AverageX = 0;					//平均X
	uint16 PercentSum = 0;					//权重之和

	//从第三个点开始
	for (i = 0;i < Middle_PointNum - 1;i++)
	{
		AverageX += MiddleLinePoint[3 + i][0] * PointPercent[i];
		PercentSum += PointPercent[i];
	}

	//前瞻方向
	AverageX += MiddleLinePoint[3 + Middle_PointNum + 10][0] * PointPercent[Middle_PointNum - 1];
	PercentSum += PointPercent[Middle_PointNum - 1];

	AverageX /= PercentSum;

	return AverageX;
}

/*
//找中线平均X
uint16 Middle_AverageX(int16 MiddleLinePoint[PointNum][2]) 
{
	uint8 i = 0,j = 0;									
	int16 Middle_PartPoint[Middle_PointNum];			//存放增大的几个点X的数组
	int16 StartY = GrayImage_Height - 1,StopY = 0;		//Y值减小起始点Y，结束点Y
	int16 PointGap;										//两点间隔
	uint8 AverageX;										//中线平均X

	StartY = MiddleLinePoint[0][1];

	//找到减小结束点Y
	for (i = 0;i < Middle_PointNum - 1;i++)
	{
		if (MiddleLinePoint[i][1] <= MiddleLinePoint[i + 1][1])
		{
			StopY = MiddleLinePoint[i][1];
			break;
		}
	}

	PointGap = (StartY - StopY) / Middle_PointNum;		//求两点间隔

	//将几个点存入数组
	for (i = 0;i < Middle_PointNum;i++)
	{
		for (j = 0;j < PointNum;j++)
		{
			if (MiddleLinePoint[j][1] == StartY - i * PointGap)
				break;
		}

		Middle_PartPoint[i] = MiddleLinePoint[j][0];
	}

	AverageX = (Middle_PartPoint[0] * 35 + Middle_PartPoint[1] * 30 + Middle_PartPoint[2] * 20 + Middle_PartPoint[3] * 10 + Middle_PartPoint[4] * 5) / 100;

	return AverageX;
}
*/

//PID
void Angle_PID_Process()
{
	// PID_Init();
	AverageX = Middle_AverageX(MiddleLinePoint);
	Angle_PID.Actual = AverageX;
	PID_Pos(&Angle_PID);
	Angle_Set = SERVO_MiddlePos + Angle_PID.Out;
}
// -----------------------------------------舵机角度环-----------------------------------------------------

// -----------------------------------------速度环-----------------------------------------------------
float LeftWheel_V = 0,RightWheel_V = 0;

//外环角度环
PID_t WheelAngle_PID = 
{
	GrayImage_Wide / 2,		//目标值，由用户设定
	0,						//实际值，从传感器读取
	0,						//输出值，作用于执行器
	
	5,						//比例项权重
	0,						//积分项权重
	0,						//微分项权重
	
	0,						//本次误差
	0,						//上次误差
	0,						//误差积分
	
	200,						//输出限幅的最大值
	-200,					//输出限幅的最小值
};

//内环速度环
PID_Inc Wheel_PID_Left =
{		
	0,		//目标值，由用户设定
	0,		//实际值，从传感器读取
	0,	
	0,			//输出值，作用于执行器
	
	6.6,			//比例项权重
	1.6,			//积分项权重
	0,			//微分项权重
	
	0,		//本次误差
	0,		//上次误差
	0,		//前两次误差
	
	5000,		//输出限幅的最大值
	50,		//输出限幅的最小值
};

PID_Inc Wheel_PID_Right =
{		
	0,		//目标值，由用户设定
	0,		//实际值，从传感器读取
	0,	
	0,			//输出值，作用于执行器
	
	6.6,			//比例项权重
	1.6,			//积分项权重
	0,			//微分项权重
	
	0,		//本次误差
	0,		//上次误差
	0,		//前两次误差
	
	5000,		//输出限幅的最大值
	50,		//输出限幅的最小值
};

// #define BasicV			250
float BasicV = 250;

void Wheel_PID_Process()
{
	static uint16 Now_AverageX = 47,Last0_AverageX = 47,Last1_AverageX = 47,Last2_AverageX = 47;

	Now_AverageX = AverageX;
	if (abs(Now_AverageX - Last0_AverageX) > 15)
	{
		Now_AverageX = Now_AverageX > Last0_AverageX ? (Last0_AverageX + 5) : (Last0_AverageX - 5);
	}

	//均值滤波
	Now_AverageX = (Now_AverageX + Last0_AverageX + Last1_AverageX + Last2_AverageX) / 4;

	//外环输出值
	if (Now_AverageX <= 20)
		WheelAngle_PID.Actual = 20;
	else if (Now_AverageX >= 67)
		WheelAngle_PID.Actual = 67;
	else
		WheelAngle_PID.Actual = Now_AverageX;
	
	Last2_AverageX = Last1_AverageX;
	Last1_AverageX = Last0_AverageX;
	Last0_AverageX = Now_AverageX;

	if (WheelAngle_PID.Actual >= 54 || WheelAngle_PID.Actual <= 40)			//差不多为直线的时候不要抖动
	{
		PID_Pos(&WheelAngle_PID);
		LeftWheel_V = BasicV - WheelAngle_PID.Out;
		RightWheel_V = BasicV + WheelAngle_PID.Out;
	}
	else
	{
		LeftWheel_V = BasicV;
		RightWheel_V = BasicV;
	}

	//左轮
	Wheel_PID_Left.Target = LeftWheel_V;
	Wheel_PID_Left.Actual = Encoder_LeftCnt;
	PID_Increase(&Wheel_PID_Left);
	Motor_SetDuty(PWM_L,Wheel_PID_Left.Out);

	//右轮
	Wheel_PID_Right.Target = RightWheel_V;
	Wheel_PID_Right.Actual = Encoder_RightCnt;
	PID_Increase(&Wheel_PID_Right);
	Motor_SetDuty(PWM_R,Wheel_PID_Right.Out);
}

// -----------------------------------------速度环-----------------------------------------------------
