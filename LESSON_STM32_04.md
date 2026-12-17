# LESSON_STM32_04 · 第 15 章 启动文件详解

> 只读不写的一章。目标：知道芯片上电后到 `main()` 第一行之间发生了什么，
> 以及为什么中断函数名是"天生定好的"。

## 1. 启动文件是什么

`Libraries\CMSIS\startup\startup_stm32f10x_hd.s`，358 行汇编。
**芯片复位后 CPU 执行的第一段代码就是它**（复位向量指向其中的 `Reset_Handler`）。

文件头注释自己列了五件事：

1. 设置初始 SP（栈指针）
2. 设置初始 PC = `Reset_Handler`
3. 填向量表（各异常/中断的入口地址）
4. 配置时钟系统（其实交给了 `SystemInit`）
5. 跳到 C 库的 `__main`，最终调用 `main()`

## 2. 三块内容

| 块 | 位置 | 作用 |
|---|---|---|
| 栈 / 堆定义 | 第 28–48 行 | `Stack_Size = 0x400`(1KB)、`Heap_Size = 0x200`(512B) |
| 向量表 | 第 54–159 行 | 76 个 4 字节入口，共 `0x130` = 304 字节 |
| 复位处理 + 异常弱定义 | 第 163 行起 | `Reset_Handler` 与 60 多个 `B .` 死循环 |

### 栈的写法

```asm
Stack_Size      EQU     0x00000400
                AREA    STACK, NOINIT, READWRITE, ALIGN=3
Stack_Mem       SPACE   Stack_Size
__initial_sp
```

- `NOINIT`：启动时不初始化（不清零），省启动时间
- `SPACE Stack_Size`：占 1KB 空间
- `__initial_sp`：**标签放在 SPACE 之后，所以它的地址 = 栈区末尾（高地址）**
- 栈向下增长（满减栈），所以栈顶必须是高地址

本项目 map 实测：`__initial_sp = 0x20000400`
→ 原因：RAM 从 `0x20000000` 开始，STACK 段被排在最前，1KB 后就是 `0x20000400`。

### 向量表的写法

```asm
__Vectors       DCD     __initial_sp       ; 第 1 个字：栈顶
                DCD     Reset_Handler      ; 第 2 个字：复位入口
                DCD     NMI_Handler
                DCD     HardFault_Handler
                ...（内核异常）
                DCD     WWDG_IRQHandler
                DCD     PVD_IRQHandler
                ...（外设中断）
```

**硬件复位动作（Cortex-M3 硬连线）**：

```
MSP ← *(0x00000000)      ; 第一个字装栈指针
PC  ← *(0x00000004)      ; 第二个字装程序计数器
```

（F103 把 Flash 起始 `0x08000000` 重映射到 `0x00000000`，所以向量表实际放在 `0x08000000`。）

本项目 .hex 前两行实证（小端）：

```
0x08000000: 00 04 00 20   → 0x20000400  = __initial_sp
0x08000004: 45 01 00 08   → 0x08000145  = Reset_Handler（最低位 1 = Thumb 状态）
```

### Reset_Handler 只有 4 条指令

```asm
Reset_Handler   PROC
                LDR     R0, =SystemInit
                BLX     R0            ; ① 调 SystemInit() —— 时钟、向量表重定位
                LDR     R0, =__main
                BX      R0            ; ② 进 C 库入口 __main
                ENDP
```

顺序：**`SystemInit()` → `__main` → `main()`**

- `SystemInit` 在 `system_stm32f10x.c`：开 HSE、配 PLL 到 72MHz、设置向量表偏移（第 16 章讲）
- `__main` 是 ARMCC 库的初始化入口，**不是 C 的 `main`**：
  它负责把 `.data` 从 Flash 拷到 RAM、把 `.bss` 清零、初始化堆栈，然后才调 `main()`
- 所以 `main()` 里全局变量已经是初值，栈也已经可用

### `[WEAK]` 弱符号

启动文件给每个中断都写了这样的定义：

```asm
SysTick_Handler PROC
                EXPORT  SysTick_Handler   [WEAK]
                B       .
                ENDP
```

`B .` = 原地死循环（**中断一旦进来就死机**）。
`[WEAK]` 表示"弱符号"：链接时如果别处有同名**强定义**，就用别处的；没有就用这个死循环。

`User\stm32f10x_it.c` 里就有空实现（第 137 行）：

```c
void SysTick_Handler(void)
{
}
```

**这就是"中断函数名必须叫 SysTick_Handler、EXTI0_IRQHandler"的原因**——名字是向量表里写死的，
你在 `.c` 里写同名函数，链接器自动用你的覆盖弱的。

### 最后一段：`__MICROLIB` 分支

```asm
IF :DEF:__MICROLIB
    EXPORT __initial_sp / __heap_base / __heap_limit
ELSE
    IMPORT __use_two_region_memory
    EXPORT __user_initial_stackheap   ; 告诉 C 库栈/堆在哪
ENDIF
```

我们工程勾了 `Use MicroLIB`，走 IF 分支，直接导出符号，不需要 `__user_initial_stackheap`。

## 3. 本项目的实测数据（`build/Target 1/Template.map`）

| 符号 | 值 | 含义 |
|---|---|---|
| `__Vectors` | `0x08000000` | 向量表起始（flash 开头） |
| `__Vectors_Size` | `0x130` = 304 | 76 个向量 × 4 字节 |
| `Reset_Handler` | `0x08000145` | 复位入口（Thumb 位=1） |
| `__initial_sp` | `0x20000400` | 栈顶 = RAM 起始 + 1KB |
| `Total ROM Size` | 1432 字节 | 整个程序才 1.4KB |

## 4. 与后续章节的连接

| 章节 | 启动文件里对应的地方 |
|---|---|
| 第 16 章 RCC | `Reset_Handler` 第一行调的 `SystemInit` |
| 第 17 章 中断概览 | 向量表 + NVIC |
| 第 18 章 EXTI | 在 `stm32f10x_it.c` 里写 `EXTI0_IRQHandler` 覆盖弱定义 |
| 第 19 章 SysTick | `SysTick_Handler` 已存在，只需填内容 |

## 5. 自测题

1. 复位后 CPU 从哪两个地址取值？分别装进哪个寄存器？
2. `__initial_sp = 0x20000400` 是怎么算出来的？为什么不是 `0x20000000` 或 `0x20010000`？
3. `Reset_Handler` 里为什么不直接 `B main`，而要先调 `SystemInit`、再调 `__main`？
4. `__main` 和 `main` 有什么区别？
5. 你要写一个 EXTI0 中断服务函数，函数名应该叫什么？为什么启动文件里已经有这个名字了你还能覆盖它？

## 6. 动手验证（不写代码）

1. 打开 `13_Key\Project\build\Target 1\Template.map`，搜 `__initial_sp`，看是不是 `0x20000400`
2. 调试停在 `main()` 时，在 Debug Console 执行：
   - `x/2wx 0x08000000` → 应看到 `0x20000400` 和 `0x08000145`
   - `p/x $sp` → 应为 `0x200003xx` 附近（栈顶往下用掉了一点）
3. 打开 `User\stm32f10x_it.c`，确认里面确实有 `SysTick_Handler` 的空定义
