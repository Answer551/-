#include "Control.h"
#include "math.h"
#include <stdbool.h>

#define IMG_CX          320      // 图像中心X坐标
#define IMG_CY          240      // 图像中心Y坐标
#define INIT_ANGLE_X    135.0f   // 舵机X轴初始角度
#define INIT_ANGLE_Y    70.0f    // 舵机Y轴初始角度
#define DEADZONE        5        // 死区阈值（像素）
#define MAX_LOST_FRAMES 150       // 丢失判定阈值（约3秒 @20ms周期）
#define RETURN_KP       0.10f    // 回归控制比例系数

/* 当前舵机角度 */
float angle_x = INIT_ANGLE_X;   
float angle_y = INIT_ANGLE_Y;

/*
//Y轴参数
float Y_Kp = 0.010, Y_Ki = 0.0001, Y_Kd = 0.02;
//X轴参数
float X_Kp = 0.010, X_Ki = 0.0001, X_Kd = 0.02; 	 

//Y轴参数
float Y_Kp = 0.013, Y_Ki = 0.0001, Y_Kd = 0.035;
//X轴参数
float X_Kp = 0.013, X_Ki = 0.0001, X_Kd = 0.035; 	 
*/

//Y轴参数
float Y_Kp = 0.007, Y_Ki = 0.0007, Y_Kd = 0.001;
//X轴参数
float X_Kp = 0.007, X_Ki = 0.0007, X_Kd = 0.001; 	

/* 控制状态 */
float X_integral = 0, Y_integral = 0;
uint16_t lost_counter = 0;

void TIM3_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM3, TIM_FLAG_Update) == SET)
	{
        TIM_ClearITPendingBit(TIM3, TIM_FLAG_Update);
        
        /* 目标有效性检测 */
        _Bool target_valid = (opencv_x != 0xFFFF) && 
                            (opencv_y != 0xFFFF) &&
                            (opencv_x <= 640) && 
                            (opencv_y <= 480);
        
        if(target_valid) {
            lost_counter = 0;
            
            /* 正常追踪模式 */
            float x_output = Servo_PID_X(opencv_x - IMG_CX, 0); 
            angle_x -= x_output;
            
            float y_output = Servo_PID_Y(opencv_y - IMG_CY, 0);
            angle_y -= y_output;
        } 
        else {
            if(++lost_counter > MAX_LOST_FRAMES) {
                /* 回归初始位置模式 */
                float x_err = INIT_ANGLE_X - angle_x;
                float y_err = INIT_ANGLE_Y - angle_y;
                
                // 比例控制直接调整角度
                angle_x += x_err * RETURN_KP;
                angle_y += y_err * RETURN_KP;
                
                // 清空积分防止累积
                X_integral = 0;Y_integral = 0;
            }
        }

        /* 舵机角度限幅保护 */
        angle_x = angle_x > 225 ? 225 : (angle_x < 45 ? 45 : angle_x);
        angle_y = angle_y > 225 ? 225 : (angle_y < 45 ? 45 : angle_y);
        
        /* 更新舵机角度 */
        Servo_SetAngleX(angle_x);
        Servo_SetAngleY(angle_y);
	}
}

float Servo_PID_Y(int current, int target)
{
    static float err_last = 0; // Y轴状态保持
    float err = current - target;
    
    /* 目标丢失时特殊处理 */
    if(lost_counter > MAX_LOST_FRAMES) {
        Y_integral *= 0.8f;  // 快速衰减积分项
        return 0.8f * err;    // 仅使用比例项回归
    }
    
    /* 正常PID计算 */
    if (abs(err) < DEADZONE) {
        Y_integral *= 0.9f;  // 渐消积分
        err_last = 0;
        return 0;
    }
    
    Y_integral += err * 0.3;
    Y_integral = Y_integral > 1000 ? 1000 : (Y_integral < -1000 ? -1000 : Y_integral);
    
    float derivative = err - err_last;
    float output = Y_Kp*err + Y_Ki*Y_integral + Y_Kd*derivative;
    
    err_last = err;
    return output;
}

float Servo_PID_X(int current, int target)
{
    static float err_last = 0; // X轴状态保持
    float err = current - target;
    
    if(lost_counter > MAX_LOST_FRAMES) {
        X_integral *= 0.8f;
        return 0.8f * err;
    }
    
    if (abs(err) < (DEADZONE+3)) {
        X_integral *= 0.9f;
        err_last = 0;
        return 0;
    }
    
    X_integral += err * 0.3;
    X_integral = X_integral > 1000 ? 1000 : (X_integral < -1000 ? -1000 : X_integral);
    
    float derivative = err - err_last;
    float output = X_Kp*err + X_Ki*X_integral + X_Kd*derivative;
    
    err_last = err;
    return output;
}