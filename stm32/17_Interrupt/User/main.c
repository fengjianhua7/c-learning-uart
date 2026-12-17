#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_clkconfig.h"

static void Delay(volatile uint32_t n)
{
    while (n--)
    {
    }
}

int main(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    HSE_SetSysClock(RCC_PLLMul_2); /* 72MHz */
    LED_Init();                    /* 三个 LED 初始为灭（高电平） */

    /* TODO 1 已填：NVIC 里给 EXTI0 通道开门并定优先级 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); /* 2 位抢占 + 2 位子，全程序只调一次 */

    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    while (1)
    {
        /* TODO 2 已填：软件触发一次 EXTI0 中断（STIR 只写，只能整体赋值） */
        NVIC->STIR = EXTI0_IRQn;

        Delay(1000000); /* 等一会儿，否则 72MHz 下灯翻太快看不清 */
    }
}
