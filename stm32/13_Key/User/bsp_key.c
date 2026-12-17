#include "bsp_key.h"

/* 粗略毫秒延时：空循环凑数，volatile 防止 -O2 优化掉整个循环 */
static void Key_DelayMs(uint32_t ms)
{
    volatile uint32_t i;
    while (ms--) { for (i = 0; i < 1800; i++) { } }
}

/*
 * KEY1 = PA0，KEY2 = PC13
 * 板上已有外部下拉电阻：松开读 0，按下读 1
 * 所以用浮空输入（GPIO_Mode_IN_FLOATING），不开内部上下拉
 */
void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC, ENABLE);

    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   /* 输入模式库函数不读它，填上防以后改输出漏 */

    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
}

/*
 * 检测一次按下：读到高电平 → 延时 10ms 消抖 → 再确认 → 等松手
 * 返回 1 = 检测到一次有效按下，0 = 没有
 */
uint8_t Key_Scan(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == 1)     /* 第一次读到按下 */
    {
        Key_DelayMs(10);                                 /* 等过抖动窗口 */
        if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == 1) /* 再确认 */
        {
            while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == 1) { }  /* 等松手 */
            return 1;
        }
    }
    return 0;
}
