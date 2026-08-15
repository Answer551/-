#ifndef __CONTROL_H
#define __CONTROL_H
#include "sys.h"

float Servo_PID_X(int current, int target);
float Servo_PID_Y(int current, int target);

#endif