#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

#define LED_GPIO_PORT   GPIOB
#define LED_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_PIN_ALL     (GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_5)
//#define LED_PIN_ALL     (GPIO_Pin_0 | GPIO_Pin_1 )

void LED_Init(void);

#endif /* __BSP_LED_H */
