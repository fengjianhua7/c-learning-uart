#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_clkconfig.h"

/* 空循环延时：num 越大越久；时钟越慢，同样 num 花的时间越长 */
static void Delay(volatile uint32_t num)
{
    while (num--)
    {
    }
}

int main(void)
{
    /* TODO 1: 配系统时钟 —— 放在 LED_Init() 之前！
     *   先用 HSE_SetSysClock(RCC_PLLMul_9);   // 72MHz
     *   烧录看现象，再改成 HSE_SetSysClock(RCC_PLLMul_2);  // 16MHz
     *   为什么必须在 LED_Init 之前？因为 HSE_SetSysClock 里第一句 RCC_DeInit()
     *   会把所有外设时钟复位（GPIOB 的时钟也会被关掉）。
     */
    HSE_SetSysClock(RCC_PLLMul_9); /* 先按 16MHz 跑 */

    LED_Init(); /* 三个 LED 默认关闭（PB0/PB1/PB5 高电平） */

    while (1)
    {
        /* TODO 2: 让 PB0 闪烁：亮 → 延时 → 灭 → 延时
         *   亮 = GPIO_ResetBits(GPIOB, GPIO_Pin_0)
         *   灭 = GPIO_SetBits(GPIOB, GPIO_Pin_0)
         *   延时不小于 Delay(1000000)
         */
        GPIO_ResetBits(GPIOB, GPIO_Pin_0); /* 亮 */
        Delay(1000000);
        GPIO_SetBits(GPIOB, GPIO_Pin_0); /* 灭 */
        Delay(1000000);
    }
}
