# LESSON_STM32_05 · 第 16 章 RCC 配置系统时钟

> 先读不写。目标：看懂 `SystemInit()` 干了什么、时钟树是怎么从 8MHz 变成 72MHz、以及为什么 APB1 只有 36MHz。
> 这一章是后面所有章节的地基：SysTick 时基、USART 波特率、定时器 PWM 全都要用它。

## 1. 为什么要配时钟

STM32 上电后默认跑 **HSI 内部 RC 振荡器 8MHz**。这个时钟：
- 精度差（几个百分点，随温度漂移）
- 只有 8MHz，外设算波特率、定时都不方便

板上有一颗 **8MHz 外部晶振 HSE**，把它经 **PLL 倍频 ×9** 才能到最高 **72MHz**。
配置时钟 = 让系统从 HSI 切换到"HSE → PLL → 72MHz"这条路。

## 2. 时钟树（F103 简化版）

```
HSE 外部晶振 8MHz ──► PLL ×9 ──► PLLCLK 72MHz ──┐
HSI 内部 8MHz ──/2──► 4MHz     ─────────────────┼─► SW 选择 ─► SYSCLK 72MHz
HSE 直通 8MHz ───────────────────────────────────┘
                                                         │
                                                         ▼
                                               AHB 分频 HPRE = /1
                                                         │
                                                     HCLK 72MHz
                                              ┌──────────┴──────────┐
                                              ▼                     ▼
                                    APB2 分频 PPRE2 = /1      APB1 分频 PPRE1 = /2
                                    PCLK2 = 72MHz             PCLK1 = 36MHz
                                    GPIOA~E / USART1 / SPI1   TIM2~7 / USART2/3 / I2C / SPI2
```

三个硬性上限（**超了就死机/外设失灵**）：

| 时钟 | 上限 | 原因 |
|---|---|---|
| SYSCLK / HCLK | **72 MHz** | 芯片规格 |
| PCLK2（APB2） | 72 MHz | 挂高速外设（GPIO、USART1、SPI1、ADC） |
| PCLK1（APB1） | **36 MHz** | 挂低速外设，所以必须 /2 |

**HSI 进 PLL 必须再除以 2**（库函数里 `RCC_PLLSource_HSI_Div2`），所以 HSI 路线最高只有 `4MHz×16 = 64MHz`。

另外还有：
- **Flash 等待周期**：72MHz 下 Flash 读不过来，必须设 `FLASH_ACR` 的 LATENCY=2（48–72MHz 区间）+ 开启预取缓冲。不设会直接进 HardFault。
- **SysTick / 内核时钟**：来自 HCLK（可 /1 或 /8），第 19 章用。

## 3. 相关寄存器

| 寄存器 | 偏移 | 关键位 |
|---|---|---|
| `RCC->CR` | 0x00 | HSION(0) HSIRDY(1) HSEON(16) HSERDY(17) PLLON(24) PLLRDY(25) |
| `RCC->CFGR` | 0x04 | SW[1:0] 时钟源选择（00=HSI 01=HSE 10=PLL）；SWS[3:2] 实际生效源；HPRE[7:4]；PPRE1[10:8]；PPRE2[13:11]；PLLSRC(16)；PLLXTPRE(17)；PLLMUL[21:18] |
| `RCC->APB2ENR` | 0x18 | 外设时钟门控（第 12 章用过 bit3=GPIOB、bit2=GPIOA、bit4=GPIOC） |

注意：**`RCC->CR` 里的 ON 位是"请求"，RDY 位是"就绪"**，两个都要看；配 `CFGR` 的 SW 是"请求"，SWS 是"当前真正在用的源"，切换要等 SWS 变过去才算成功。

## 4. 六步配置流程（库函数版，野火 `HSE_SetSysClock`）

```c
RCC_DeInit();                          // ① 复位 RCC 到默认
RCC_HSEConfig(RCC_HSE_ON);             // ② 开 HSE
HSEStartUpStatus = RCC_WaitForHSEStartUp();  //    等 HSERDY
if (HSEStartUpStatus == SUCCESS) {
    FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable); // ③ Flash 预取
    FLASH_SetLatency(FLASH_Latency_2);                    //    2 等待周期
    RCC_HCLKConfig(RCC_SYSCLK_Div1);   // ④ AHB = SYSCLK
    RCC_PCLK2Config(RCC_HCLK_Div1);    //    APB2 = HCLK
    RCC_PCLK1Config(RCC_HCLK_Div2);    //    APB1 = HCLK/2（36MHz）
    RCC_PLLConfig(RCC_PLLSource_HSE_Div1, pllmul); // ⑤ PLL 源 HSE + 倍频
    RCC_PLLCmd(ENABLE);                // ⑥ 开 PLL
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET) { } // 等 PLLRDY
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK); // ⑦ 切 SYSCLK 到 PLL
    while (RCC_GetSYSCLKSource() != 0x08) { }  // 等 SWS=10
}
```

## 5. `SystemInit()` 里已经替你做了（寄存器版）

`Libraries\CMSIS\system_stm32f10x.c`：
- 文件顶部 `#define SYSCLK_FREQ_72MHz 72000000` → 决定调用 `SetSysClockTo72()`
- `SetSysClockTo72()`（约 987 行）就是第 4 节的六步，只是全用裸寄存器写：
  - `RCC->CR |= RCC_CR_HSEON` → 轮询 `HSERDY`
  - `FLASH->ACR` 设预取 + `LATENCY_2`
  - `RCC->CFGR` 设 `HPRE_DIV1`、`PPRE2_DIV1`、`PPRE1_DIV2`
  - `RCC->CFGR` 清 `PLLSRC|PLLXTPRE|PLLMULL`，写 `PLLSRC_HSE | PLLMULL9`
  - `RCC->CR |= PLLON` → 等 `PLLRDY`
  - `RCC->CFGR` 写 `SW_PLL` → 等 `SWS == 0x08`
- 最后 `SCB->VTOR = FLASH_BASE`（向量表在 Flash 开头，呼应第 15 章）
- 所以**进入 `main()` 时时钟已经是 72MHz**，你什么都不用做。

## 6. 怎么验证它在工作

调试停在 `main()` 后，Debug Console 读：

```
p/x *(unsigned int*)0x40021000     // RCC->CR    应为 0x0303xxxx（HSEON/HSERDY/PLLON/PLLRDY 都是 1）
p/x *(unsigned int*)0x40021004     // RCC->CFGR  应为 0x001D040A
```

`CFGR = 0x1D040A` 拆开：

| 位 | 值 | 含义 |
|---|---|---|
| [1:0] SW | `10` | 选 PLL |
| [3:2] SWS | `10` | 实际是 PLL |
| [10:8] PPRE1 | `100` | APB1 = HCLK/2 |
| [16] PLLSRC | `1` | PLL 源 = HSE |
| [21:18] PLLMUL | `0111` | ×9 |

还可以看 `SystemCoreClock` 变量（应为 `72000000`）。

## 7. 什么时候需要自己改时钟

- **低功耗**：降频降功耗
- **HSE 起不来**：掉到 HSI 8MHz 跑（精度差但能活）
- **换晶振**：板子换 12MHz，`HSE_VALUE` 与倍频要改
- **超频**（不推荐）：`×16 = 128MHz` 会挂

## 8. 自测题

1. 为什么 APB1 必须 ÷2，不能像 APB2 一样 ÷1？
2. HSI 直接经 PLL 最高只能 64MHz，为什么？要得到 72MHz 必须用什么？
3. 72MHz 时要设 Flash 等待周期 2，不设会发生什么？
4. `RCC->CFGR` 里 SW 和 SWS 有什么区别？为什么切换时钟要 while 等 SWS？
5. 如果 `SystemInit` 没跑（比如你手动跳过），直接进 `main` 开串口算波特率，会有什么问题？

## 9. 下一步动手（讲完再做）

把 `13_Key` 复制为 `16_RCC`，加入 `bsp_clkconfig.c/h`（野火例程同款），在 `main()` 里
调 `HSE_SetSysClock(RCC_PLLMul_2)`（16MHz），用 LED 闪烁快慢对比 72MHz 与 16MHz。
