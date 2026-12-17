#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_key.h"

int main(void)
{
    LED_Init();     /* 三个 LED 先点上 */
    GPIO_SetBits(LED_GPIO_PORT, LED_PIN_ALL);
    Key_Init();     /* 按键初始化（TODO 在 bsp_key.c 里） */

    while (1)
    {
        if (Key_Scan(GPIOA, GPIO_Pin_0) == 1)            /* 检测到一次按下 */
        {
            GPIOB->ODR ^= GPIO_Pin_0;   /* 翻转 PB0 的 LED */
           //GPIO_ResetBits(LED_GPIO_PORT, LED_PIN_ALL);
        }

         if (Key_Scan(GPIOC, GPIO_Pin_13) == 1)            /* 检测到一次按下 */
        {
           // GPIOB->ODR ^= GPIO_Pin_0;   /* 翻转 PB0 的 LED */
           GPIO_SetBits(LED_GPIO_PORT, LED_PIN_ALL);
        }

    }

}
