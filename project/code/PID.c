#include "zf_common_headfile.h"
#include "PID.h"
#include "Servo.h"
#include "Image.h"
#include "Motor.h"

//调PID其实只需要改Target,Actual,Kp,Ki,Kd即可

/**
  * 函    数：PID初始化
  * 参    数：p 指定结构体的地址
  * 返 回 值：无
  */
void PID_Init(PID_t *p)
{
	/*把PID表示状态的参数清零，避免之前遗留的参数对本次启动造成影响*/
	p->Target = 0;
	p->Actual = 0;
	p->Out = 0;
	p->Error0 = 0;
	p->Error1 = 0;
	p->ErrorInt = 0;
}

void PID_Formular(PID_t *p,uint8 PID_Select)
{
	if (PID_Select == 0)			//Angle_PID
	{
		p->Out = p->Kp * p->Error0
			+ p->Ki * p->ErrorInt
			+ p->Kd * (p->Error0 - p->Error1);
	}
	else if (PID_Select == 1)		//LeftWheel_PID
	{
		p->Out = p->Kp * p->Error0
			+ p->Ki * p->ErrorInt * 0.1
			+ p->Kd * (p->Error0 - p->Error1);
	}
	
}

/**
  * 函    数：PID计算及结构体变量值更新
  * 参    数：p 指定结构体的地址
  * 返 回 值：无
  */
void PID_Update(PID_t *p,uint8 PID_Select)
{
	/*获取本次误差和上次误差*/
	p->Error1 = p->Error0;					//获取上次误差
	p->Error0 = p->Target - p->Actual;		//获取本次误差，目标值减实际值，即为误差值
	
	/*外环误差积分（累加）*/

	/*如果Ki不为0，才进行误差积分，这样做的目的是便于调试*/
	/*因为在调试时，我们可能先把Ki设置为0，这时积分项无作用，误差消除不了，误差积分会积累到很大的值*/
	/*后续一旦Ki不为0，那么因为误差积分已经积累到很大的值了，这就导致积分项疯狂输出，不利于调试*/
	if (p->Ki != 0)				//如果Ki不为0
	{
		p->ErrorInt += p->Error0;	//进行误差积分
	}
	else							//否则
	{
		p->ErrorInt = 0;			//误差积分直接归0
	}
	
	PID_Formular(p,PID_Select);
	
	/*输出限幅*/
	if (p->Out > p->OutMax) {p->Out = p->OutMax;}	//限制输出值最大为结构体指定的OutMax
	if (p->Out < p->OutMin) {p->Out = p->OutMin;}	//限制输出值最小为结构体指定的OutMin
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
	
	1,						//比例项权重
	0,						//积分项权重
	0,						//微分项权重
	
	0,						//本次误差
	0,						//上次误差
	0,						//误差积分
	
	16,						//输出限幅的最大值
	-16,					//输出限幅的最小值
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
	uint16 AverageX = 0;

	// PID_Init();
	AverageX = Middle_AverageX(MiddleLinePoint);
	Angle_PID.Actual = AverageX;
	PID_Update(&Angle_PID,0);
	Angle_Set = SERVO_MiddlePos + Angle_PID.Out;
}
// -----------------------------------------舵机角度环-----------------------------------------------------

// -----------------------------------------左后轮速度环-----------------------------------------------------
uint16 LeftWheel_V = 0,RightWheel_V = 0;
float LeftPID_Target = 0;
/*
PID_t LeftWheel_PID =
{
	250,					//目标值，由用户设定
	0,						//实际值，从传感器读取
	0,						//输出值，作用于执行器
	
	5,						//比例项权重
	0,						//积分项权重
	0,						//微分项权重
	
	0,						//本次误差
	0,						//上次误差
	0,						//误差积分
	
	5000,						//输出限幅的最大值
	-5000,					//输出限幅的最小值

};
*/
PID_Inc LeftWheel_PID =
{		
	0,		//目标值，由用户设定
	0,		//实际值，从传感器读取
	0,	
	0,			//输出值，作用于执行器
	
	4.5,			//比例项权重
	0.5,			//积分项权重
	0,			//微分项权重
	
	0,		//本次误差
	0,		//上次误差
	0,		//前两次误差
	
	10000,		//输出限幅的最大值
	-10000,		//输出限幅的最小值
};

void LeftWheel_PID_Process()
{
	LeftWheel_PID.Target = LeftPID_Target;
	LeftWheel_PID.Actual = Encoder_LeftCnt;
	PID_Increase(&LeftWheel_PID);

	Motor_SetDuty(PWM_L,LeftWheel_PID.Out);
}

// -----------------------------------------左后轮速度环-----------------------------------------------------

// -----------------------------------------右后轮速度环-----------------------------------------------------
float RightPID_Target = 0;

PID_Inc RightWheel_PID =
{		
	0,		//目标值，由用户设定
	0,		//实际值，从传感器读取
	0,	
	0,			//输出值，作用于执行器
	
	3.5,			//比例项权重
	0.58,			//积分项权重
	0,			//微分项权重
	
	0,		//本次误差
	0,		//上次误差
	0,		//前两次误差
	
	10000,		//输出限幅的最大值
	-10000,		//输出限幅的最小值
};

void RightWheel_PID_Process()
{
	RightWheel_PID.Target = RightPID_Target;
	RightWheel_PID.Actual = Encoder_RightCnt;
	PID_Increase(&RightWheel_PID);

	Motor_SetDuty(PWM_R,RightWheel_PID.Out);
}

// -----------------------------------------右后轮速度环-----------------------------------------------------
