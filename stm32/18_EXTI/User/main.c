#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_exti.h"

int main(void)
{
    LED_Init();         /* 三灯初始为灭（高电平） */
    EXTI_Key_Config();  /* KEY1(PA0) 接到 EXTI0：GPIO + AFIO + EXTI + NVIC 一次配完 */

    while (1)
    {
        /* 主循环什么都不用做：按键由中断处理，CPU 在这里空转 */
    }
}
