# LESSON_STM32_07 · 第 18 章 EXTI 外部中断

> 第 17 章学了"中断在 NVIC 这一层怎么配"，第 18 章解决"信号从 GPIO 怎么一路送到 NVIC"。
> 工程 `stm32\18_EXTI`：KEY1(PA0) 按下 → 上升沿 → EXTI0 → NVIC → `EXTI0_IRQHandler` → 翻转 PB0。

---

## 1. 一条线的完整链路（背下来）

```
PA0 引脚 ──► AFIO_EXTICR1 选线 ──► EXTI 边沿检测 ──► EXTI_IMR 屏蔽 ──► EXTI_PR 挂起 ──► NVIC ──► CPU
             (GPIO_EXTILineConfig)   (RTSR/FTSR)       (中断使能)        (挂起标志)     (ISER)
```

对应代码就是五步：

| 步 | 做什么 | 代码 | 写的寄存器 |
|---|---|---|---|
| ① | 开时钟 | `RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA \| RCC_APB2Periph_AFIO, ENABLE)` | `RCC_APB2ENR` bit2 + bit0 |
| ② | 引脚配输入 | `GPIO_Init` 浮空输入 | `GPIOA_CRL` |
| ③ | **选线** | `GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0)` | `AFIO_EXTICR1` |
| ④ | 配 EXTI 线 | `EXTI_Init`（Line/Mode/Trigger/LineCmd） | `EXTI_IMR/RTSR/FTSR` |
| ⑤ | 配 NVIC | `NVIC_Init` | `NVIC_ISER` / `NVIC_IP` |

**AFIO 时钟最容易漏**：`AFIO_EXTICR1` 属于 AFIO 外设（`0x40010000`），不开它的时钟，写进去无效，现象是按键完全没反应。

---

## 2. 为什么要"选线"：EXTI 只有 20 条线，GPIO 有 16×5 个

F103 的 EXTI 只有 20 条中断/事件线：

| 线 | 来源 |
|---|---|
| EXTI0 ~ EXTI15 | **GPIO**，但每条线只能挂 1 个引脚 |
| EXTI16 | PVD 输出 |
| EXTI17 | RTC 闹钟 |
| EXTI18 | USB 唤醒 |
| EXTI19 | 以太网唤醒 |

**同号线只能选一个端口**：EXTI0 可以接 PA0 / PB0 / PC0 / PD0 / PE0 里的一个，由 `AFIO_EXTICR1` 的 `EXTI0[3:0]` 四位决定（0000=PA, 0001=PB, 0010=PC, 0011=PD, 0100=PE）。

- EXTI0~3 → `AFIO_EXTICR1`（偏移 `0x08`）
- EXTI4~7 → `AFIO_EXTICR2`（`0x0C`）
- EXTI8~11 → `AFIO_EXTICR3`（`0x10`）
- EXTI12~15 → `AFIO_EXTICR4`（`0x14`）

所以 **PA0 和 PB0 不能同时做 EXTI 中断**。需要两个按键中断时，第二个必须换线，比如 PC13 → EXTI13。

---

## 3. EXTI 寄存器（`EXTI_BASE = 0x40010400`）

| 偏移 | 寄存器 | 作用 |
|---|---|---|
| `0x00` | `IMR` | 中断屏蔽，1 = 允许该线产生中断 |
| `0x04` | `EMR` | 事件屏蔽（事件模式用） |
| `0x08` | `RTSR` | 上升沿触发选择，1 = 上升沿触发 |
| `0x0C` | `FTSR` | 下降沿触发选择，1 = 下降沿触发 |
| `0x10` | `SWIER` | 软件中断事件，写 1 可软件触发该线（类似第 17 章的 STIR） |
| `0x14` | `PR` | **挂起寄存器，1 = 该线有中断待处理；写 1 清除** |

`EXTI_Init` 内部就是按 `EXTI_Line` 位掩码写 `IMR/RTSR/FTSR`；`EXTI_ClearITPendingBit(line)` 就是 `EXTI->PR = line;`（写 1 清，不能读-改-写）。

**RTSR 和 FTSR 可以同时置 1** → 双边沿触发（`EXTI_Trigger_Rising_Falling`）。

---

## 4. 中断服务函数必须清挂起标志（和软件触发的区别）

- 第 17 章用 `NVIC->STIR` 触发：挂起位在 NVIC 里，**进入 ISR 时硬件自动清**，所以 ISR 里什么都不用做。
- 真实 EXTI：挂起位在 `EXTI_PR` 里，**硬件不会自动清**。ISR 里不清，退出后 PR 还是 1，立刻又进中断 → 看起来像卡死在中断里。

标准写法：

```c
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_INT_EXTI_LINE) != RESET)  /* 确认是本线 */
    {
        GPIOB->ODR ^= GPIO_Pin_0;                       /* 做该做的事 */
        EXTI_ClearITPendingBit(KEY1_INT_EXTI_LINE);     /* 清 PR：写 1 清除 */
    }
}
```

`EXTI_GetITStatus` 读 `PR` 和 `IMR` 两个位，两个都为 1 才返回 SET；`EXTI_GetFlagStatus` 只看 `PR`。

---

## 5. 触发沿怎么选

KEY1 接 PA0，板上外部下拉电阻，**松开 = 低，按下 = 高**（第 13 章已实测）。

| 触发沿 | 什么时候进中断 |
|---|---|
| `EXTI_Trigger_Rising` | 按下瞬间（0 → 1） |
| `EXTI_Trigger_Falling` | 松开瞬间（1 → 0） |
| `EXTI_Trigger_Rising_Falling` | 按下和松开各一次 |

**消抖怎么办？** 机械按键按下瞬间会抖 5–20ms，上升沿可能触发多次。中断里不能放 `Delay(10)`（中断里不做长活），标准做法是**中断里只置标志/记录时间，主循环消抖处理**（或者用定时器做消抖）。第 13 章的轮询消抖思路不变，只是把"检测"从主循环挪到中断。

---

## 6. 坑清单

1. **忘开 AFIO 时钟** → 选线无效，按键无反应。
2. **忘清 `EXTI_PR`** → 退出中断立刻重进，程序像卡死。
3. **`EXTI_Line` 和引脚号不一致**（如 PA0 配了 `EXTI_Line1`）→ 编译通过，永不触发。
4. **同号线端口冲突**（PA0 和 PB0 都想要 EXTI0）→ 后者覆盖前者。
5. **`NVIC_PriorityGroupConfig` 重复调用** → 只最后一次生效（第 17 章）。
6. **在 ISR 里做长活**（延时、printf、等按键松开）→ 阻塞其他中断与主循环。
7. **`EXTI_ClearITPendingBit` 写成 `|=`** → 写 1 清除的寄存器，读-改-写可能把别的挂起位也清掉或行为异常，应整体赋值（库函数已处理）。

---

## 7. 动手验收

| # | 操作 | 期望 |
|---|---|---|
| 1 | 构建 | 0 Error 0 Warning |
| 2 | 烧录运行 | 三灯灭（PB0 初始灭） |
| 3 | 按一下 KEY1 | PB0 亮；再按一下灭 |
| 4 | 按住不放 3 秒 | 只翻转一次（边沿触发，电平保持不会重复触发） |
| 5 | 在 `EXTI0_IRQHandler` 打**断点** | 按 KEY1 时命中，单步看 `EXTI->PR` 被清零 |

---

## 8. 扩展：KEY2(PC13) 也要中断

PC13 → EXTI13 → 共享向量 `EXTI15_10_IRQn` → 函数名 `EXTI15_10_IRQHandler`。注意 EXTI10~15 共用同一个中断入口，进去后要判断是哪条线：

```c
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line13) != RESET)
    {
        GPIOB->ODR ^= GPIO_Pin_1;
        EXTI_ClearITPendingBit(EXTI_Line13);
    }
}
```

选线用 `GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13)`（写 `AFIO_EXTICR4` 的 EXTI13[3:0] = 0010）。
