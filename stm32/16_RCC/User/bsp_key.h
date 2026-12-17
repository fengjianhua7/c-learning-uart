#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 按键 KEY1 接 PA0：板载外部下拉电阻，按下读 1，松开读 0 */
#define KEY_GPIO_PORT   GPIOA
#define KEY_GPIO_CLK    RCC_APB2Periph_GPIOA
#define KEY_GPIO_PIN    GPIO_Pin_0

void Key_Init(void);
uint8_t Key_Scan(GPIO_TypeDef* GPIOx,uint16_t GPIO_Pin);
void Key_DelayMs(uint32_t ms);

#endif /* __BSP_KEY_H */
