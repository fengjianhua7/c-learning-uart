#include "bsp_exti.h"

/* NVIC 这一层：给 EXTI0 通道开门 + 定优先级 */
static void NVIC_Configuration(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 分组：2 位抢占 + 2 位子优先级（全工程只调一次） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_INT_EXTI_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/* 把 KEY1(PA0) 接到 EXTI0 上：GPIO -> AFIO -> EXTI -> NVIC 一条线配完 */
void EXTI_Key_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;

    /* ① 开时钟：GPIOA 端口时钟 + AFIO 时钟（选线寄存器 AFIO_EXTICRx 在 AFIO 里） */
    RCC_APB2PeriphClockCmd(KEY1_INT_GPIO_CLK, ENABLE);

    /* ② 按键引脚配成浮空输入（板上已有外部下拉电阻） */
    GPIO_InitStructure.GPIO_Pin   = KEY1_INT_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_INT_GPIO_PORT, &GPIO_InitStructure);

    /* ③ 选线：把 PA0 接到 EXTI0（写 AFIO_EXTICR1 的 EXTI0[3:0] = 0000） */
    GPIO_EXTILineConfig(KEY1_INT_EXTI_PORTSOURCE, KEY1_INT_EXTI_PINSOURCE);

    /* ④ 配 EXTI 线：中断模式（不是事件模式）、上升沿触发、打开屏蔽 */
    EXTI_InitStructure.EXTI_Line    = KEY1_INT_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* ⑤ NVIC 通道使能 + 优先级 */
    NVIC_Configuration();
}
