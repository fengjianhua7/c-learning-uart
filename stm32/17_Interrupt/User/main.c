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

    HSE_SetSysClock(RCC_PLLMul_9); /* 72MHz（你之前改成 Mul_2 测过速度，这里改回 72MHz）
                                     注意：倍频系数必须与注释一致 —— HSE 8MHz × 9 = 72MHz；
                                     写成 Mul_5 实际只跑 40MHz，注释说 72 就是自相矛盾。
                                     讲义第 16 章实测 CFGR=0x001D040A → PLLMUL[21:18]=9，对应的就是这个值。 */
    LED_Init();                    /* 三个 LED 初始为灭（高电平） */

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); /* 2 位抢占 + 2 位子，全程序只调一次 */

    /* 中断 1：EXTI0，抢占 2（数值大 = 优先级低） */
    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 中断 2：EXTI1，抢占 1（数值小 = 优先级高，可以打断 EXTI0） */
    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;

    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    while (1)
    {
        /* 只从主循环触发 EXTI0；EXTI1 是在 EXTI0 的 ISR 里被触发的 */
        NVIC->STIR = EXTI0_IRQn;

        Delay(1000000);
    }
}
