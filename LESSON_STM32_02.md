# LESSON_STM32_02 · 第 11 章 从零新建库函数工程

> **目标**：不复制任何现成工程，从空文件夹建出一个能编译、能下载、能点亮的工程。
> **验收**：`F7` 编译 **0 Error 0 Warning**；下载后 **PB5 的 LED 亮**；`GPIOB->CRL` 低 16 位变成 `0x4443` 之外的值（具体见第 8 节）。
> **预计**：1.5 – 2 小时。

---

## 0. 为什么这一步必须自己做

野火的例程能跑，是因为它在你看不见的地方已经替你做了 17 个决定（选器件、加宏、加路径、选启动文件……）。**任何一项错，报错信息都和"代码写错了"长得一模一样。** 自己建一次，你就有了诊断所有工程问题的坐标系。

建完之后你的价值在于：**换一块板子、换一个芯片型号，你知道要改哪 4 个地方。**

---

## 1. 目录结构（已替你建好）

工程根目录：`C:\Users\fengjianhua\Desktop\learning\stm32\Template`

```
Template\
├─ Doc\                                  空，放说明文档
├─ Libraries\
│  ├─ CMSIS\
│  │  ├─ core_cm3.h                      Cortex-M3 内核寄存器定义
│  │  ├─ stm32f10x.h                     ★ 全片寄存器映射（第 6 章学的那张表）
│  │  ├─ system_stm32f10x.c              上电时钟初始化，SystemInit() 在这
│  │  ├─ system_stm32f10x.h
│  │  └─ startup\
│  │     └─ startup_stm32f10x_hd.s       ★ 启动文件（大容量 HD）
│  └─ STM32F10x_StdPeriph_Driver\
│     ├─ inc\   23 个 .h                 各外设的库函数声明
│     └─ src\   23 个 .c                 各外设的库函数实现
├─ Project\
│  ├─ Listings\                          映射文件、反汇编清单输出到这里
│  └─ Objects\                           .axf/.hex/.o 输出到这里
└─ User\
   ├─ main.c                             你自己写（现在还不存在）
   ├─ stm32f10x_conf.h                   ★ 库的总开关，include 了 23 个外设头
   ├─ stm32f10x_it.c                     中断服务函数（默认空实现）
   └─ stm32f10x_it.h
```

三个 ★ 是新手最容易漏的。

**注意我故意没拷 `core_cm3.c`。** 书 11.2 节第 1 条说它「实际不需要」，第 2 条说用 AC6 编译器时**必须**去掉它。你用的是 AC5，留着也不报错，但既然用不到就不放——少一个文件少一个疑问。

---

## 2. Keil 新建工程

### 2.1 建空工程

1. `Project → New uVision Project...`
2. 保存位置选 **`Template\Project\`**，文件名 `Template`，保存
3. 弹出器件选择框 → 展开 `STMicroelectronics` → 选 **`STM32F103VE`** → OK

> 板子是 F103VE（512 KB Flash / 64 KB RAM），属于**大容量**产品线，这决定了后面用 `_hd` 的启动文件和 `STM32F10X_HD` 宏。选错型号，启动文件和宏都会跟着错。

### 2.2 关键一问：要不要自动加启动文件

接下来会弹窗问 *"Copy Startup code to project folder and add file to project?"*

**选 `否 (No)`。**

因为 `Libraries\CMSIS\startup\` 里已经有 `startup_stm32f10x_hd.s` 了。点「是」会再生成一份 `startup_stm32f103xe.s` 放进工程，两份启动文件都定义 `Reset_Handler`，链接时报 **multiply defined**。

这一步选错是最高频的第一个坑。

### 2.3 建 4 个组，加文件

在左侧 `Project` 窗口的 `Target 1` 上右键 → `Manage Project Items...`，建 4 个组（Groups），然后逐个加文件：

| 组名 | 加入的文件 | 位置 |
|---|---|---|
| `Startup` | `startup_stm32f10x_hd.s` | `Libraries\CMSIS\startup\` |
| `CMSIS` | `system_stm32f10x.c` | `Libraries\CMSIS\` |
| `FWlib` | **23 个 `.c` 全加** | `Libraries\STM32F10x_StdPeriph_Driver\src\` |
| `User` | `main.c`、`stm32f10x_it.c` | `User\` |

三条规则：

1. **只加 `.c` 和 `.s`，不加 `.h`。** 头文件不参与编译，放进工程只是方便双击打开，不影响构建。真正的「头文件能不能被找到」由第 3 节的 Include Paths 决定。
2. **FWlib 一开始全加 23 个。** 先求跑通，第 7 节再做减法。少加一个就可能 `Undefined symbol`。
3. **`main.c` 现在还不存在**，先在 `User\` 里新建一个空文件 `main.c`（Keil 里 `File → New` 后另存为，或者记事本另存，注意编码选 ANSI/UTF-8 无 BOM 都行），加进工程，内容第 4 节再写。

### 2.4 看一眼组里的图标

加对了的话，`.s` 文件前面是绿色小三角（汇编），`.c` 是蓝色（C 源文件）。如果某个文件图标是灰的或者带个感叹号，说明路径失效，删掉重加。

---

## 3. 魔术棒七项配置

点工具栏的魔术棒（`Options for Target`，快捷键 `Alt+F7`）。

### 3.1 Target 页

| 项目 | 值 | 为什么 |
|---|---|---|
| Xtal (MHz) | `8.0` | 板载晶振 8 MHz，只影响仿真时序显示，不影响代码 |
| **Use MicroLIB** | **勾上** | 精简版 C 库。以后用 `printf` 重定向到串口必须靠它 |

### 3.2 Output 页

| 项目 | 值 |
|---|---|
| Select Folder for Objects | `..\Objects` |
| **Create HEX File** | **勾上** |

`..\Objects` 里的 `..` 表示「上一级」，即从 `Project\` 回到 `Template\`。这样 `.axf`/`.hex` 就落到 `Template\Project\Objects\`。

### 3.3 Listing 页

| 项目 | 值 |
|---|---|
| Select Folder for Listings | `..\Listings` |

### 3.4 C/C++ 页（最关键的一页）

**Define 框**（注意是英文逗号，不能有空格）：

```
USE_STDPERIPH_DRIVER,STM32F10X_HD
```

两个宏各管一件事：

- `STM32F10X_HD` —— 告诉 `stm32f10x.h`「我是大容量芯片」，它会据此选择寄存器定义和中断向量数量。**不定义它，编译会直接停在 `#error "Please select first the target STM32F10x device used in your application"`。**
- `USE_STDPERIPH_DRIVER` —— 让 `stm32f10x.h` 去 `#include "stm32f10x_conf.h"`。**不定义它，`GPIO_InitTypeDef` 这些类型全部找不到。**

**Include Paths 框**（点右边 `...`，用文件夹浏览器逐个添加，**不要手打**）：

```
..\Libraries\CMSIS
..\Libraries\STM32F10x_StdPeriph_Driver\inc
..\User
```

三条路径对应三处 `#include`：

| 路径 | 谁需要它 |
|---|---|
| `..\Libraries\CMSIS` | `stm32f10x.h`、`core_cm3.h`、`system_stm32f10x.h` |
| `..\Libraries\STM32F10x_StdPeriph_Driver\inc` | `stm32f10x_gpio.h`、`stm32f10x_rcc.h`、`misc.h`…… |
| `..\User` | `stm32f10x_conf.h`、`stm32f10x_it.h` |

**Optimization 选 `Level 0 (-O0)`。** 这条不是给现在用的，是给调试用的——只有 `-O0` 才能可靠地在 Watch 里看局部变量、单步不乱跳（昨晚踩过）。

### 3.5 Debug 页

右上角下拉框选 **`CMSIS-DAP Debugger`**（这是仿真器，不是芯片）。选完点右边 `Settings`：

- `Port` 选 **`SW`**（不是 JTAG）
- 左边应能看到 `IDCODE`，说明连上了
- 切到 `Flash Download` 页，确认有 **`STM32F10x High-density Flash`**，且勾了 `Reset and Run`

> 没有 `High-density Flash` 算法的话，下载会报 `No Algorithm found`。点 `Add` 手动加上。

### 3.6 Utilities 页

选 **`Use Debug Driver`**（默认项），不要选 `Use Target Driver for Flash Programming` 之外的其它。

---

## 4. 写 main.c（这部分你自己写）

四个动作，按顺序：

1. **开 GPIOB 的时钟** —— 用 `RCC_APB2PeriphClockCmd()`，参数是「哪个外设」+ 「ENABLE」。外设宏在 `stm32f10x_rcc.h` 里。
2. **声明一个 `GPIO_InitTypeDef` 结构体变量**，填三个字段：
   - `GPIO_Pin` = PB5（宏在 `stm32f10x_gpio.h`）
   - `GPIO_Mode` = 推挽输出（枚举名以 `GPIO_Mode_Out_` 开头，自己找完整名）
   - `GPIO_Speed` = 50 MHz
3. **调 `GPIO_Init()`**，第一个参数是端口（`GPIOB`），第二个是上一步那个结构体的地址。
4. **点亮**：`GPIO_ResetBits()` 输出低电平。

> **为什么低电平是亮？** 指南者的 LED 是共阳极接法：LED 正极接 3.3 V，负极接引脚。引脚输出低（0 V）才有电压差、才导通。所以 `GPIO_ResetBits` = 亮，`GPIO_SetBits` = 灭。这和直觉相反，但昨晚例程里 `GPIO_SetBits` 三个脚是「全灭」，已经验证过了。

最后加一个 `while (1) { }` 空循环。**`main()` 不能返回**——嵌入式程序没有操作系统可以「返回」给它，跑出 `main` 就是跑飞。

### 你自己要回答的三个问题（写完代码对照检查）

1. 不开时钟直接配 GPIO，会发生什么？（提示：写进去的值去哪了）
2. `GPIO_Mode_Out_PP` 这个枚举值传给库之后，最终落到 `CRL` 的哪几位、值是多少？（昨晚看过：`currentmode = 0x03`）
3. `GPIO_ResetBits` 内部操作的是 `ODR` 还是 `BRR`？（去 `stm32f10x_gpio.c` 里看，别猜）

---

## 5. 编译

`F7`（Build）。

**合格线：`0 Error(s), 0 Warning(s)`。**

Warning 也要清零。SPL 在 AC5 下通常是干净的，出现 warning 说明你的宏或路径有问题，不要放过。

## 6. 下载与验证

1. 板子单独上电，DAP 四根线接好（3.3V / GND / SWDIO / SWCLK）
2. `Ctrl+F5`（Download and Start Debug），或 `F8` 只下载
3. 如果没自动跑，按板子上的复位键

**看到 PB5 的灯亮 = 成功。**

顺手做一次寄存器验证（这才是这一章的真正收获）：调试状态下 Watch 里加 `GPIOB->CRL`，Hex 显示。

| 时刻 | 预期 |
|---|---|
| 复位后、进 main 前 | `0x44484444`（PB4 是 JTAG 的 `8`，昨晚确认过） |
| 开时钟后 | 还是 `0x44484444`（开时钟不改 CRL） |
| 配完 PB5 后 | `0x44384444`（bit[23:20] 的 `4` → `3`） |

`0x3` = `CNF=00`（推挽）+ `MODE=11`（50 MHz），就是你昨晚在 `GPIO_Init` 里看到的 `currentmode = 0x03`。

---

## 7. 建好之后：一次减法实验（强烈建议）

工程能跑之后，做这个实验，你会真正理解「加文件」的规则：

1. 在 `FWlib` 组里，**只保留** `stm32f10x_gpio.c`、`stm32f10x_rcc.c`、`misc.c`，其余 20 个从组里 `Remove`（**不是删文件**，只是移出工程）
2. `F7` 重新编译

结果：**仍然 0 Error，仍然能点亮。**

原因：链接器只挑「被调用到的函数」所在的 `.o` 文件。你没调 `ADC_Init`，就不需要 `stm32f10x_adc.c`。

然后做一个反向实验：把 `stm32f10x_gpio.c` 也 `Remove`，再编译——

```
Error: L6218E: Undefined symbol GPIO_Init (referred from main.o)
```

**这两次实验合起来，就是「工程里该加哪些文件」的完整答案：加到不报 undefined 为止。**

做完记得把 3 个文件加回来（或者就保持精简版，以后用到哪个外设再加哪个，这是更专业的做法）。

---

## 8. 五个必踩坑速查

| 报错 | 原因 | 解法 |
|---|---|---|
| `cannot open source input file "stm32f10x.h"` | Include Paths 缺 `..\Libraries\CMSIS` | 3.4 节补路径 |
| `#error "Please select first the target STM32F10x device used"` | 没定义 `STM32F10X_HD` | 3.4 节 Define 框 |
| `GPIO_InitTypeDef` 未定义 / `unknown type name` | 没定义 `USE_STDPERIPH_DRIVER` | 同上 |
| `L6218E: Undefined symbol GPIO_Init` | `stm32f10x_gpio.c` 没加进 FWlib 组 | 2.3 节 |
| `L6218E: Undefined symbol SystemInit` | `system_stm32f10x.c` 没加进 CMSIS 组 | 2.3 节 |
| `multiply defined` / `Reset_Handler` 重复 | 启动文件加了两份 | 删掉 `startup_stm32f103xe.s`，只留 `_hd.s` |
| `No Cortex-M Device found` | DAP 线序 / 板子没供电 / Port 选了 JTAG | 检查四根线，Settings 里改 SW |
| `No Algorithm found` | Flash 算法没加 | 3.5 节 Flash Download → Add |

---

## 9. 验收清单

- [ ] `Template\Project\Template.uvprojx` 存在，工程里有 4 个组
- [ ] `Alt+F7 → C/C++` 里两个宏、三条路径一字不差
- [ ] `F7` 输出 `0 Error(s), 0 Warning(s)`
- [ ] `Project\Objects\Template.hex` 已生成
- [ ] 板子上 PB5 的 LED 亮
- [ ] Watch 里 `GPIOB->CRL` = `0x44384444`
- [ ] 减法实验做过了，见过 `Undefined symbol GPIO_Init` 长什么样

七项全勾，第 11 章结束。下一站第 12 章：把点灯写成 `bsp_led.c` + `main.c` 两层结构，并加上按键输入。
