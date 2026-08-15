#ifndef __PWM_H
#define __PWM_H
#include "sys.h"

void Servo_PWM_Init(void);
void PWM_SetCompare3(uint16_t Compare);
void PWM_SetCompare4(uint16_t Compare);

#endif
