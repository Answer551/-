#ifndef __SERIAL_H
#define __SERIAL_H

#include "stdio.h"
#include "sys.h"                  // Device header

void Serial_Init(void);
void Serial_SendByte(uint16_t Data);



#endif
