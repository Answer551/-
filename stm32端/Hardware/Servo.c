#include "stm32f10x.h"                  // Device header
#include "PWM.h"

void Servo_Init(void)
{
	Servo_PWM_Init();
}

void Servo_SetAngleX(float Angle)
{
    Angle = Angle < SERVO_MIN ? SERVO_MIN : 
           (Angle > SERVO_MAX ? SERVO_MAX : Angle);	
	PWM_SetCompare3(Angle / 180 * 2000 + 500);
}
void Servo_SetAngleY(float Angle)
{
    Angle = Angle < SERVO_MIN ? SERVO_MIN : 
           (Angle > SERVO_MAX ? SERVO_MAX : Angle);		
	PWM_SetCompare4(Angle / 180 * 2000 + 500);
}

float abs(float num)
{
	if(num>=0)return num;
	if(num<0)return -num;

}