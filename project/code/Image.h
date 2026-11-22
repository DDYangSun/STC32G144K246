#ifndef __IMAGE_H__
#define __IMAGE_H__

//------------------------------修改分辨率--------------------------------------------
//----------------------------------------------------------------------------------
#define CompressImage       1                       //1为压缩图像，0为不压缩图像，默认不压缩

#if CompressImage == 2                              //压缩分辨率为63 * 40

    #define GrayImageArray     mt9v03x_image_Compress
    #define GrayImage_Wide      63
    #define GrayImage_Height    40
    
#elif CompressImage == 1

    #define GrayImageArray     mt9v03x_image_Compress
    #define GrayImage_Wide      94
    #define GrayImage_Height    60

#elif CompressImage == 0
           
    #define GrayImageArray     mt9v03x_image
    #define GrayImage_Wide      188                 //分辨率为188 * 120
    #define GrayImage_Height    120

#endif
//----------------------------------------------------------------------------------


#define FilterThreshold_Max     255 * 7             //周围7个点为白色
#define FilterThreshold_Min     255 * 1             //周围7个点为黑色

#define PointNum                GrayImage_Height    //取点的个数，现在每一行存一个，后面的点可覆盖

void Image_Init(void);
void Image_Process(void);

extern uint8 LeftLine_StartX,RightLine_StartX;
extern uint8 LeftLine_StartY,RightLine_StartY;

extern int16 LeftLinePoint[PointNum][2],RightLinePoint[PointNum][2];
extern int16 MiddleLinePoint[PointNum][2];
extern uint8 TFT_State;

extern uint8 mt9v03x_image_Compress[GrayImage_Height][GrayImage_Wide];

#endif