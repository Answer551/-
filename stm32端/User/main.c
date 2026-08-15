#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "Serial.h"
#include "LED.h"
#include "string.h"
#include "Servo.h"
#include "Timer.h"
#include "Control.h"

/*
舵机云台
	X轴 PB8
	Y轴 PB9
OLED
	SCL PA8
	SDA PA9
串口
	RX PA3
	TX PA2
*/

int main(void)
{
	
	OLED_Init();
	LED_Init();
	SystemInit();
	Serial_Init();
	Servo_Init();
	Timer_TIM3_Init(1999, 719);
	
  Servo_SetAngleX(45);	//x轴舵机归中
  Servo_SetAngleY(60);	//y轴舵机归中
	OLED_ShowString(2, 1, "opencv_x:");
	OLED_ShowString(3, 1, "opencv_y:");
	OLED_ShowString(1, 1, "made of ante");
	OLED_ShowString(4, 1, "state:"); 
	
    while(1)
    { 
		OLED_ShowNum (2,10,opencv_x,5);
		OLED_ShowNum (3,10,opencv_y,5);
		if(opencv_x==65535&&opencv_y==65535)	OLED_ShowString(4, 7, "_lost");
		else OLED_ShowString(4, 7, "_find");
		printf ("%d,%d,%d,%d,%f,%f,%f,%f\n",320,opencv_x ,240,opencv_y,X_integral,angle_x ,Y_integral,angle_y);
    }
    }
	
