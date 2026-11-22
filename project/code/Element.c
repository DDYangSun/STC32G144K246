#include <zf_common_headfile.h>
#include "Image.h"
#include "Element.h"
#include "MATH.H"

// ------------------------------------圆环--------------------------------------------------------
uint8 State = 0;                //总状态，直道，状态1，2...
uint8 Circular_Dir = 0;         //左右圆环,0为左圆环，1为右圆环

int16 K_Threshold = 230;

uint8 White_X = 0,White_Y = 0;          //白黑白的初始白点位置
uint8 Left_WBW = 0,Right_WBW = 0;       //左右白黑白的标志位，是否白黑白

uint8 LeftCornerX,LeftCornerY;
uint8 RightCornerX,RightCornerY;


//#define K_Threshold             230

/*一点都不好用
#define Cross_Threshold             3
//用叉积判断是否是直线
// (cross = (x1-x0)*(yi-y0)-(y1-y0)*(xi-x0))       叉积公式
uint8 LineIsStraight(int16 SidePoint[PointNum][2])
{
    uint8 Straight_Flag = 1;
    uint8 i;
    int16 Cross = 0;
    
    for (i = 1;i < 10;i++)
    {
        Cross = (((SidePoint[4][0] - SidePoint[0][0]) * (SidePoint[4 * i][1] - SidePoint[0][1]))
        - ((SidePoint[4][1] - SidePoint[0][1]) * (SidePoint[4 * i][0] - SidePoint[0][0])));

        if (abs(Cross) > Cross_Threshold)
        {
            Straight_Flag = 0;
            break;
        }
    }

    return Straight_Flag;
}
*/

//用斜率是否是直线
uint8 LineIsStraight(int16 SidePoint[PointNum][2])
{
    uint8 Straight_Flag;
    uint8 i;
    int16 FirstK = 0,K = 0,K_Last = 0;            //斜率

    int16 dx;
    FirstK = (SidePoint[4][1] - SidePoint[0][1]) / (SidePoint[4][0] - SidePoint[0][0]);
    for (i = 1;i < 10;i++)
    {
        dx = (SidePoint[4 * i + 4][0] - SidePoint[4 * i][0]);
        if (dx == 0)
        {
            dx = 1;
        }
        K = (SidePoint[4 * i + 4][1] - SidePoint[4 * i][1]) * 100 / (SidePoint[4 * i + 4][0] - SidePoint[4 * i][0]);

        if (abs(K - FirstK) < K_Threshold)
        {
            Straight_Flag = 1;
        }
        else
        {
            Straight_Flag = 0;
            return Straight_Flag;
        }
    }

    return Straight_Flag;
}

#define Left            0
#define Right           1

//找下方的角点          上左上左找
void Find_CornerPoint(uint8 Dir,uint8 GrayImageArr[GrayImage_Height][GrayImage_Wide],uint8 StartX,uint8 StartY,uint8 *CornerX,uint8 *CornerY)         //初始点为边线点的左右的黑点
{
    uint8 i = 0;
    uint8 x = StartX,y = StartY;
    for (i = 0;i < GrayImage_Height * 2;i++)
    {
        if (Dir == Right)
            x = x - 1;
        else
            x = x + 1;
        if (GrayImageArr[y][x] == 0)
            continue;
        else
        {
            if (Dir == Right)
            {
                x = x + 1;
                y = y - 1;
            }
            else
            {
                x = x - 1;
                y = y - 1;
            }
        }

        if (GrayImageArr[y][x] == 0)
            continue;
        else
            break;
    }

    *CornerX = x;
    *CornerY = y + 1;
}

/* 这个逻辑不合理，圆环不一定是在边界开始处想上找能找到白黑白
//寻找白黑白的初始白点
void FindWBW_InitPoint(uint8 GrayImageArr[GrayImage_Height][GrayImage_Wide],uint8 StartX,uint8 StartY,uint8 *x,uint8 *y)                 //初始点为边线起始点的左右一点
{
    uint8 i = 0;
    for (i = 0;i < GrayImage_Height;i++)
    {
        if (GrayImageArr[StartY - i][StartX] == 255)
        {
            *x = StartX;
            *y = StartY - i;
            return;
        }
    }

    *x = StartX;
    *y = StartY;
}
*/

//判断白黑白        0为不是白黑白，1为是白黑白
uint8 Jump_WBW(uint8 Dir,uint8 GrayImageArr[GrayImage_Height][GrayImage_Wide],uint8 StartX,uint8 StartY,uint8 *CornerX,uint8 *CornerY)            //White Black White            初始点为白点
{
    uint8 i = 0;
    uint8 x = 0,y = 0;
    uint8 y_Last;

    Find_CornerPoint(Dir,GrayImageArr,StartX,StartY,CornerX,CornerY);
    x = *CornerX,y = *CornerY - 1;
    for (i = 0;i < GrayImage_Height;i++)
    {
        y_Last = y;
        y -= 1;
        if (GrayImageArr[y][x] == 0)
        {
            break;
        }
    }
    if (y_Last == y)
        return 0;

    for (i = 0;i < GrayImage_Height;i++)
    {
        y_Last = y;
        y -= 1;
        if (GrayImageArr[y][x] == 255)
        {
            break;
        }
    }
    if (y_Last == y)
        return 0;

    return 1;
}

//判断白黑白进程
uint8 IsWBW_Process(uint8 Dir,uint8 GrayImageArr[GrayImage_Height][GrayImage_Wide],uint8 StartX,uint8 StartY,uint8 *x,uint8 *y)
{
    uint8 IsWBW_Flag = 0;

    IsWBW_Flag = Jump_WBW(Dir,GrayImageArr,StartX,StartY,x,y);

    return IsWBW_Flag;
}

void Circular_Process()
{
    switch(State)
    {
        case 0:
            Left_WBW = IsWBW_Process(Left,GrayImageArray,LeftLine_StartX - 1,LeftLine_StartY,&LeftCornerX,&LeftCornerY);
            Right_WBW = IsWBW_Process(Right,GrayImageArray,RightLine_StartX - 1,RightLine_StartY,&RightCornerX,&RightCornerY);

            if (LineIsStraight(LeftLinePoint) == 0 && LineIsStraight(RightLinePoint) == 1 && Left_WBW == 1)          //左圆环
                Circular_Dir = 0;
            else if (LineIsStraight(LeftLinePoint) == 1 && LineIsStraight(RightLinePoint) == 0 && Right_WBW == 1)          //右圆环
                Circular_Dir = 1;
            else
                Circular_Dir = 2;

        break;

        case 1:

        break;
    }
}

