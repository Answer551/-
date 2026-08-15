/* PWM.c - 双舵机PWM控制 */
#include "stm32f10x.h"
#include "PWM.h"

void Servo_PWM_Init(void)
{
    // 1. 开启时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);  // 使能TIM4时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE); // 使能GPIOB时钟

    // 2. 配置GPIO（双通道）
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;  // 复用推挽输出模式
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;

    // 配置PB8（TIM4通道3，X轴舵机）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 配置PB9（TIM4通道4，Y轴舵机）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 3. 定时器基础配置
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_TimeBaseStruct.TIM_Period = 20000-1;       // 20ms周期（50Hz）
    TIM_TimeBaseStruct.TIM_Prescaler = 72-1;       // 72MHz/72=1MHz
    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStruct);

    // 4. PWM通道配置
    TIM_OCInitTypeDef TIM_OCStruct;
    TIM_OCStruct.TIM_OCMode = TIM_OCMode_PWM1;    // PWM模式1
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCStruct.TIM_OCPolarity = TIM_OCPolarity_High;

    // 通道3配置（X轴）
    TIM_OCStruct.TIM_Pulse = 1500; // 初始1.5ms（中间位置）
    TIM_OC3Init(TIM4, &TIM_OCStruct);
    TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 通道4配置（Y轴）
    TIM_OCStruct.TIM_Pulse = 1500; // 初始1.5ms（中间位置）
    TIM_OC4Init(TIM4, &TIM_OCStruct);
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 5. 启动定时器
    TIM_Cmd(TIM4, ENABLE);
}

// 设置X轴舵机脉冲宽度
void PWM_SetCompare3(uint16_t Compare)
{
    TIM_SetCompare3(TIM4, Compare); // TIM4通道3
}

// 设置Y轴舵机脉冲宽度
void PWM_SetCompare4(uint16_t Compare)
{
    TIM_SetCompare4(TIM4, Compare); // TIM4通道4
}