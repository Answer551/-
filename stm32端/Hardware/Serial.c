#include "stm32f10x.h"                  // Device header
#include "stdio.h"

uint16_t USART_Rx_STA;
uint16_t USART_RX_BUF[200],opencv_x=320,opencv_y=240;

void Serial_Init(void)
{
	RCC_APB1PeriphClockCmd (RCC_APB1Periph_USART2 ,ENABLE );
	RCC_APB2PeriphClockCmd (RCC_APB2Periph_GPIOA ,ENABLE );
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode =GPIO_Mode_AF_PP ;          //复用推挽输出
	GPIO_InitStructure.GPIO_Pin =GPIO_Pin_2 ;
	GPIO_InitStructure.GPIO_Speed 	=GPIO_Speed_50MHz ;
	GPIO_Init (GPIOA ,&GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode =GPIO_Mode_IPU  ;          //上拉输入
	GPIO_InitStructure.GPIO_Pin =GPIO_Pin_3 ;
	GPIO_InitStructure.GPIO_Speed =GPIO_Speed_50MHz ;
	GPIO_Init (GPIOA ,&GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate =115200;
	USART_InitStructure.USART_HardwareFlowControl =USART_HardwareFlowControl_None ;
	USART_InitStructure.USART_Mode =USART_Mode_Tx |USART_Mode_Rx ;
	USART_InitStructure.USART_Parity =USART_Parity_No ;
	USART_InitStructure.USART_StopBits =USART_StopBits_1 ;
	USART_InitStructure.USART_WordLength =USART_WordLength_8b ; 
	USART_Init(USART2 ,&USART_InitStructure);
	
	USART_ITConfig (USART2 ,USART_IT_RXNE,ENABLE );
	
	NVIC_PriorityGroupConfig (NVIC_PriorityGroup_2 );
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel =USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd =ENABLE ;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority =1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority =1;
	NVIC_Init (&NVIC_InitStructure);
	
	USART_Cmd (USART2 ,ENABLE );
}

void Serial_SendByte(uint8_t Data)
{
	USART_SendData(USART2 ,Data);
	while(USART_GetFlagStatus(USART2 ,USART_FLAG_TXE)==RESET );
}



int fputc(int ch,FILE *F)
{
	Serial_SendByte(ch);
	return ch;
}



void USART2_IRQHandler(void)
{
    static int i = 0;
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        USART_RX_BUF[i++] = USART_ReceiveData(USART2);

        // 包头检查
        if (i == 1 && USART_RX_BUF[0] != 0xA3) i = 0;
        if (i == 2 && USART_RX_BUF[1] != 0xB3) i = 0;

        // 接收7字节后检查包尾
        if (i == 7)
        {
            if (USART_RX_BUF[6] == 0xC3)
            {
                // 组合16位数据（小端模式）
                opencv_x = USART_RX_BUF[2] | (USART_RX_BUF[3] << 8);
                opencv_y = USART_RX_BUF[4] | (USART_RX_BUF[5] << 8);
            }
            i = 0; // 重置计数器
        }
    }
    USART_ClearITPendingBit(USART2, USART_IT_RXNE);
}






