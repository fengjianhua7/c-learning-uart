# LESSON_STM32_06 · 第 17 章 STM32 中断应用概览

> 这一章只有 8 页、没有配套例程（`no.1\17-STM32中断应用总结（没有程序）`），但它是 P2 阶段的地基：
> 第 18 章 EXTI、第 19 章 SysTick、第 21 章 USART 全都要回来用这里的 NVIC 配置和优先级分组。
> 目标：**能背出优先级分组表、能算出一个中断写进 IP 寄存器的值、能说出中断编程三步。**

---

## 1. 异常与中断

书里一句话定了调：**"本章如无特别说明，异常就是中断，中断就是异常"**。

F103 的异常分两类：

| 类别 | 数量 | 说明 |
|---|---|---|
| 系统异常（内核自带） | 8 个（把 Reset、HardFault 也算上是 10 个） | 编号为**负数** |
| 外部中断（外设产生） | 60 个 | 编号**从 0 开始** |

它们统一在 `stm32f10x.h` 的 `IRQn_Type` 枚举里：

```c
typedef enum IRQn {
  /* 内核异常：编号为负 */
  NonMaskableInt_IRQn = -14,
  HardFault_IRQn      = -13,
  ...
  SysTick_IRQn        = -1,
  /* STM32 外设中断：编号从 0 起 */
  WWDG_IRQn     = 0,
  PVD_IRQn      = 1,
  ...
  EXTI0_IRQn    = 6,      /* ← PA0 的外部中断，第 18 章要用 */
  EXTI1_IRQn    = 7,
  ...
} IRQn_Type;
```

**除了 Reset / NMI / HardFault 三个被硬件定死优先级，其余全都是可编程的。**

---

## 2. NVIC（嵌套向量中断控制器）

**NVIC = Nested Vectored Interrupt Controller，嵌套向量中断控制器。**
它住在**内核里**，不是任何外设——所以它控制的是"CPU 什么时候愿意听中断"，而"外设有没有产生中断"是外设自己的事。ST 对 Cortex-M3 的 NVIC 做了裁剪，F103 只用了其中一部分。

基地址：`SCS_BASE 0xE000E000 + 0x100 = NVIC_BASE 0xE000E100`（`core_cm3.h`）。

`NVIC_Type` 结构体（`core_cm3.h`）：

```c
typedef struct {
  __IO uint32_t ISER[8];      /* 偏移 0x000  中断使能   */

       uint32_t RESERVED0[24];
  __IO uint32_t ICER[8];      /* 偏移 0x080  中断关闭   */

       uint32_t RESERVED1[24];
  __IO uint32_t ISPR[8];      /* 偏移 0x100  挂起置位   */

       uint32_t RESERVED2[24];
  __IO uint32_t ICPR[8];      /* 偏移 0x180  挂起清除   */

       uint32_t RESERVED3[24];
  __IO uint32_t IABR[8];      /* 偏移 0x200  有效位     */

       uint32_t RESERVED4[56];
  __IO uint8_t  IP[240];      /* 偏移 0x400  优先级（每个中断 1 字节） */

       uint32_t RESERVED5[644];
  __O  uint32_t STIR;         /* 偏移 0xE00  软件触发中断 */
} NVIC_Type;
```

**配置中断只用其中 4 个：**

| 寄存器 | 作用 | 写 1 的含义 |
|---|---|---|
| `ISER[n]` | 中断使能 | 对应中断开关打开 |
| `ICER[n]` | 中断清除（失能） | 对应中断开关关闭 |
| `IP[n]` | 中断优先级 | 每通道 1 字节，只用高 4 位 |
| `STIR` | 软件触发 | 写中断号 → 等价于硬件来了一个中断 |

**`ISER` 为什么是 8 个 32 位？** 8 × 32 = 256，够装 240 个通道。通道号 `n` 对应哪个字的哪一位：

```
寄存器下标 = n >> 5        （n / 32）
位号       = n & 0x1F      （n % 32）
ISER[n>>5] |= 1u << (n & 0x1F);
```

例：`EXTI0_IRQn = 6` → `ISER[0] |= 1 << 6`。`NVIC_Init` 内部就是这一行。

---

## 3. 优先级（本章最该背的部分）

### 3.1 IP 寄存器：只用高 4 位

- 每个中断在 `IP[n]` 里占 **8 bit**，理论上优先级 `0~255`
- **F103 只实现了高 4 bit**（`core_cm3.h` 里 `__NVIC_PRIO_BITS = 4`）→ 实际只有 **16 级：0~15**
- **数值越小，优先级越高**（注意和 STM32 很多"1 表示高"的寄存器相反）

### 3.2 4 位再分成两半：抢占优先级 + 子优先级

- **抢占优先级（preemption priority）**：高的一方可以**打断**正在执行的低优先级 ISR → 形成嵌套
- **子优先级（sub priority）**：**不能打断**，只决定两个同时挂起的中断**谁先执行**

### 3.3 优先级分组真值表（背下来）

由内核外设 **SCB 的 AIRCR 寄存器**（Application Interrupt and Reset Control Register，应用中断与复位控制寄存器）的 **`PRIGROUP[10:8]`** 三位决定。5 组：

| 分组 | 抢占位数 | 子优先级位数 | 抢占优先级可填 | 子优先级可填 | AIRCR 值 | 库宏 |
|---|---|---|---|---|---|---|
| Group 0 | 0 | 4 | 只有 `0` | `0~15` | `0x700` | `NVIC_PriorityGroup_0` |
| **Group 1** | 1 | 3 | `0~1` | `0~7` | `0x600` | `NVIC_PriorityGroup_1` |
| **Group 2**（默认常用） | 2 | 2 | `0~3` | `0~3` | `0x500` | `NVIC_PriorityGroup_2` |
| Group 3 | 3 | 1 | `0~7` | `0~1` | `0x400` | `NVIC_PriorityGroup_3` |
| Group 4 | 4 | 0 | `0~15` | 只有 `0` | `0x300` | `NVIC_PriorityGroup_4` |

> 记忆法：**分组号 = 抢占位数**；子优先级位数 = `4 - 抢占位数`。
> 组 0 是"没有抢占、全比子优先级"，组 4 是"全比抢占、没有子优先级"。

库函数（`misc.c`）：

```c
void NVIC_PriorityGroupConfig(uint32_t NVIC_PriorityGroup)
{
    SCB->AIRCR = AIRCR_VECTKEY_MASK | NVIC_PriorityGroup;  /* 高 16 位必须写 0x05FA 才算数 */
}
```

### 3.4 比较规则（三条，按顺序比）

```
① 抢占优先级不同  → 数值小的先执行，且可以打断正在跑的（嵌套）
② 抢占相同        → 比子优先级，数值小的先执行；但【不能】打断正在跑的
③ 两者都相同      → 比硬件中断号（IRQn 编号），编号小的先执行
```

### 3.5 写进 IP 的值怎么算

四位拼法：**抢占在高位、子优先级在低位**，然后整体左移 4 位放到字节的高 4 位：

```
IP[n] = ( (preempt << 子优先级位数) | (sub & 子优先级掩码) ) << 4
```

`NVIC_Init` 的源码就是这段（`misc.c`）：

```c
tmppriority = (0x700 - (SCB->AIRCR & 0x700)) >> 8;   /* 反推出分组号 g */
tmppre = 4 - tmppriority;                            /* 子优先级位数 */
tmpsub = 0x0F >> tmppriority;                        /* 子优先级掩码 */
tmppriority = (preempt << tmppre) | (sub & tmpsub);
tmppriority <<= 4;
NVIC->IP[channel] = tmppriority;
NVIC->ISER[channel >> 5] = 1u << (channel & 0x1F);
```

**算一个例子**（考试级）：Group 2（2 位抢占 + 2 位子），抢占 = 3，子 = 2：

```
(3 << 2 | 2) = 0b1110 = 0xE   →  IP 字节 = 0xE0
```

---

## 4. 中断编程三步

```c
/* ① 外设自己的中断使能位（每个外设的寄存器各不相同，比如 USART 的 RXNEIE、EXTI 的 IMR） */
/*    这一步在第 18/21 章才出现，本章先不涉及。 */

/* ② 配置 NVIC（第 17 章的内容） */
NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);      /* 全程序只调用一次，放 main 开头 */

NVIC_InitTypeDef s;
s.NVIC_IRQChannel                   = EXTI0_IRQn;    /* 中断源，来自 IRQn_Type 枚举 */
s.NVIC_IRQChannelPreemptionPriority = 1;             /* 抢占优先级 */
s.NVIC_IRQChannelSubPriority        = 1;             /* 子优先级 */
s.NVIC_IRQChannelCmd                = ENABLE;        /* 使能/失能 */
NVIC_Init(&s);

/* ③ 写中断服务函数，名字必须和启动文件向量表里一字不差 */
void EXTI0_IRQHandler(void)
{
    /* 这里只做最少的活：清标志、置标志、入缓冲 */
}
```

**关于 ③ 的名字**：启动文件 `startup_stm32f10x_hd.s` 里每个中断都有 `[WEAK]` 的空实现（`B .` 原地死循环）。你在 `stm32f10x_it.c` 写同名函数就覆盖它；**名字写错一位不报错，中断一来直接掉进死循环**——现象是程序卡死。

---

## 5. 四个坑

1. **`NVIC_PriorityGroupConfig` 整个程序只调一次**。重复调用等于把 `SCB->AIRCR` 反复覆盖，最后一次生效，之前按旧分组填的 IP 含义全变。
2. **`NVIC_IRQChannel` 填错不报错**：只要数值落在枚举范围内就能编译，只是那个中断永远不会响应。
3. **抢占优先级相同，不能互相打断**。子优先级只决定"同时来的时候谁先跑"。所以中断里不能做长活——做完该做的就退出，长的留给主循环。
4. **优先级数字越小越高**，不是越大越高。

---

## 6. 自测题（答完再动手）

1. Group 2 下，抢占优先级 = 3、子优先级 = 2，写进 IP 寄存器的高 4 位是多少（十六进制）？
2. Group 3 下，抢占优先级、子优先级各自允许的取值范围是多少？
3. 三个中断 A（IRQn=6，抢占 1，子 0）、B（IRQn=7，抢占 1，子 0）、C（IRQn=8，抢占 2，子 0）同时挂起，谁先执行？A 正在跑时来了 B，B 能打断吗？
4. 如果当前正在执行抢占优先级 2 的 ISR，此时来了一个抢占优先级 3 的中断，会发生什么？如果来的是抢占 2、子优先级 0 的（当前 ISR 抢占 2、子优先级 1）呢？
5. 你把 ISR 名字写成 `EXTI0_Handler`（少了 `IRQ`），编译没有报错。按下按键产生中断时会发生什么？为什么？

---

## 7. 本章没有例程，动手放在下一章

第 17 章没有配套程序。验证它只需要一件事：**不接任何外设，让 NVIC 自己产生一次中断**。
办法是用 `NVIC->STIR`（软件触发寄存器）写一个中断号，等价于"硬件来了一次中断"。

下一步会建 `17_Interrupt` 工程：
- `NVIC_PriorityGroupConfig` + `NVIC_Init` 配 `EXTI0_IRQn`
- 主循环里写 `NVIC->STIR = EXTI0_IRQn;` 触发
- `EXTI0_IRQHandler` 里翻转 LED

跑通后再进第 18 章，把"软件写 STIR"换成"PA0 真的来了上升沿"，同一个 ISR 一行不用改。
