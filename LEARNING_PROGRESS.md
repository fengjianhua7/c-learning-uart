# LEARNING_PROGRESS · C / STM32 嵌入式学习记录

> 目标：初级 MCU / 嵌入式软件工程师的独立开发能力。
> 本文件由导师维护，每次教学结束追加一条「学习记录」。
> 判定标准：**代码看起来正确 ≠ 编译成功 ≠ 运行成功 ≠ 测试覆盖充分**，四者分开标注。

## 1. 环境

| 项 | 值 |
|---|---|
| 学习目录 | `C:\Users\fengjianhua\Desktop\learning\lesson_01` |
| 编译器 | `C:\Users\fengjianhua\Documents\c\MinGW\bin\gcc.exe` |
| 严格参数 | `-std=c11 -Wall -Wextra -Werror -g` |
| IDE | VS Code（Ctrl+Shift+B）+ Keil5（STM32 侧） |
| 构建任务 | `.vscode/tasks.json`：`main.c + command.c → main.exe` |
| 日志语言 | 统一使用英文，避免 Windows 控制台 UTF-8 乱码干扰判断 |

## 2. 能力矩阵

| 模块 | 当前等级 | 依据 |
|---|---|---|
| C 基本语法、数组、循环、条件 | L3 | 多份练习独立编写并运行 |
| 函数 / 头文件 / 多文件工程 | L3 | `.c/.h` 分工、链接错误排查已实操 |
| 结构体与结构体数组 | L3 | `main.c` 用例表 + `struct_test.c` |
| 指针与缓冲区边界安全 | L2 | 会写 `NULL` 检查，`size_t`/`uint16_t` 混用隐患未评估 |
| 通信帧解析（定长三字节） | L3 | `check_command()` 完整实现 + 边界测试 |
| 逐字节流式接收 | L3 | 31A 独立写出循环、容量检查、索引与顺序全对 |
| 组帧 / 状态机 | L3 | 多帧、帧间复位、帧头帧尾位置校验、丢字节重同步均已跑通 |
| GCC 编译与错误定位 | L3 | 编译错误、链接错误、逻辑错误均实际排查过 |
| 调试器断点 / 单步 | L2 | Keil+CMSIS-DAP 与 VS Code+Cortex-Debug(gdb/OpenOCD) 两套均实操：断点、F10/F11、Watch、Registers、按地址读外设寄存器；仍未独立定位过故障 |
| STM32 寄存器与标准库基础 | L2 | 能从零搭建库函数工程（4 组 26 文件 + 魔术棒七项）并独立点亮 LED；
已建立「宏配置 → C 代码 → 寄存器值」的对应链；能用位掩码一次配置多个引脚；
能手写裸地址操作寄存器、拆解 CRL/CRH 的 CNF/MODE 编码；
已能做 GPIO 输入配置 + 按键软件消抖（第 13 章，KEY1/KEY2 双键）；
已读通启动文件（向量表/栈顶/`[WEAK]`），能用库函数切 HSE+PLL 到 72MHz 并读 `RCC->CFGR` 验证；
已用 NVIC 配置中断优先级分组并验证抢占嵌套（第 17 章，软件触发 EXTI0/EXTI1）；
已打通 EXTI 外部中断（第 18 章，PA0 上升沿 → AFIO 选线 → EXTI0 → NVIC → ISR，含清 PR 标志）；
硬件语义（电平极性、调试器驱动选择）仍需提示 |

## 3. 已完成且实际验证

- `check_command()`：`AA 01 55 → 1`、`AA 02 55 → 2`、其他 → 0。
- 入参防御：`buf == NULL`、`len < 3` → 0。
- 结构体数组用例表自动遍历，打印 `Expected / Actual / PASS / FAIL`。
- 通过数量统计 `Summary : 4/4 passed`，全通过 `return 0`，失败 `return 1`。
- PowerShell `$LASTEXITCODE` 验证退出码；故意改错期望值验证能报 FAIL。
- 严格参数下编译零警告通过。
- **31A（2026-11-10）**：独立实现逐字节接收循环（`uart_rx_test.c`），容量检查、
  `buffer[count]` 索引、`count++` 与打印顺序全部正确，编译零警告，输出
  `Received: 1/2/3 bytes`，exit code 0。
- **31B（2026-11-10）**：`count == 3` 时打印 `Frame complete`、调用
  `check_command(buffer, count)`、打印 `Command`。经导师独立复测三组输入：
  `0x01→1`、`0x02→2`、`0x09→0`，全部 exit code 0，编译零警告。
  已知瑕疵：第二参数一度误用 capacity（`sizeof`）而非 length（`count`），已改正。

## 4. 已知薄弱点（待强化）

1. `size_t count` 传给 `uint16_t len` 形参时的窄化风险未评估。
2. 缓冲区满后的策略（丢弃 / 覆盖 / 报错）尚未形成设计判断。
3. 不完整帧、错帧头、错帧尾的处理还没写过。
4. 调试器（断点、watch、单步）使用不熟练。
5. 把"AI 跑通了"与"我会了"分开：AI 辅助完成的部分不计入 L3。

## 5. 当前任务

**第 32 课 · 连续多帧接收（帧间复位）**：**功能已通过**（2026-11-12）

- 输入 6 字节 `{AA 01 55 AA 02 55}` → 输出两帧，`Command: 1` / `Command: 2`，
  第二帧 `Received` 从 1 重新计数，零警告，exit 0。（导师独立复测）
- 输入 `{AA 02 55 AA 09 55}` → `Command: 2` / `Command: 0`，通过。
- 复位位置选择：`if (count == 3)` 内、所有 `printf` 之后（即 LESSON_32 的方案 B），正确。
- 遗留：① `buffer` 用 `buffer[0]=0; buffer[1]=0; buffer[2]=0;` 三行硬编码清空，
  功能多余且违反"消除魔数"原则；② 帧长判断 `count == 3` 硬编码；
  ③ 判断点③（溢出策略）未作答。

**第 33 课 · 丢字节、错位与帧头重同步**：**已完成**（2026-11-13）

- 选定的溢出策略：**重同步（re-sync）**，理由成立（协议有明确帧头 `0xAA`）。
- 三条验收用例实测全部通过（导师独立复测）：正常两帧、丢字节恢复出 `Command: 2`、
  前置垃圾字节恢复出 `Command: 1`；零警告，exit 0；压力测试无死循环。
- **但实现走的是"回溯重扫"（backtracking rescan）路线**：靠 `i = i - 2` 把循环索引
  往后退，重新扫描已经处理过的字节。PC 批处理可行，**UART 中断（ISR）里不可能**——
  字节收到就已经过去，没有"回读"这回事。属于"仿真能跑、真机会失效"的典型。
- 其他问题：`buffer[3] = {0xAA, 0x00, 0x55}` 预填数据（第 31 课已批评过的回归），
  注释"确保长度为 3"错误（长度由 `[3]` 决定）；`buffer[3]` 与 `FRAME_LEN` 未共用；
  `size_t i - 2` 存在无符号回绕隐患；同一批字节被重复处理导致 `Invalid frame` 打印两次。
- **已重写并验收通过**：改成"写入前位置校验（positional validation）"，`i` 只增不减，
  错位时把当前字节当作新帧头重新判断一次。三条用例全部通过（导师在学员真实文件上复测）。
- 最后修掉的一处 bug：帧头判断误写成 `else if`，与"帧尾校验重置"形成**互斥**
  （exclusive），导致 `count` 清零后不再判帧头。改为顺序结构（sequential）后通过。
- 已知协议局限：`{AA AA 01 55}` 中的 `AA 01 55` 无法被识别（假帧头吃掉真帧头），
  属固定帧头协议的固有问题，非实现 bug。

**第 33 课 · 补充：命令码位置的白名单校验**：**已完成**（2026-11-13）

- 学员自行发现"`AA AA 01 55` 里 `01` 读不出来"，并尝试修复。**这个追问是本次最有价值的一步。**
- 三次尝试，前两次失败，暴露的是同一个认知缺口：**校验时机**。
  1. 第一版：在位置 2（帧尾）发现非法时，回头检查 `buffer[1] == 0xAA`，然后
     `buffer[count-1] = received[i]`。错在**覆盖**——错位是整个帧边界错了，改一格救不回来；
     而且同一字节随后又被 `buffer[count] = received[i]` 写一次，**一个字节消费两次**，
     结果是 `{AA, 01, 01}`，`Command: 0`。
  2. 第二版：改成 `buffer[1] = received[i]; count = 1;`。功能通了（`Command: 1`），
     但日志出现两次 `Received: 2 bytes`（`count` 降回 1 后又走了一遍普通写入），
     且 `{AA AA 55}` 会造出**假帧**（假帧头凑巧配上 `0x55` 帧尾 → `Command: 0`）。
  3. 第三版（导师落地）：把否决点前移到**位置 1**——`count == 1 && 字节 == 0xAA` 时
     不写 buffer、不改 `count`，直接丢弃。假帧头当场作废，走不到位置 2。
- 两种时机的量化对比：位置 2 事后补救的漏网条件是"位置 2 恰好等于 `0x55`"，概率 1/256；
  位置 1 事前否决的漏网条件不存在。播放器按 62.5 KB/s 计，前者每秒漏约 200 个假帧。
- 六条验收用例全部通过（导师独立复测，零警告，exit 0）：
  正常两帧 `1`/`2`；丢字节 `Invalid frame` + `Command: 2`；前置垃圾 `Command: 1`；
  `AA AA 01 55` → **恰好三行 `Received`** + `Command: 1`；
  `AA AA 55` 与 `AA AA AA 55` → **不出现 `Frame complete`**（关键：证明重同步发生在正确
  时机，而不是碰巧结果对了）。
- **由此确定的协议约束**：命令码不能是 `0xAA`。这是白名单方案的代价，必须写进协议文档。
  待答问题仍未答：若命令码值域扩到 `0x00`~`0xFF`，此校验失效，需改用长度字段或字节转义。

**第 34 课 · 模块化：`uart_rx.c` / `uart_rx.h`**（状态：34A 已完成，2026-11-13）

- 入口：真机 UART 中断（ISR）里不能有循环，状态必须活在函数外，所以接收逻辑必须
  长成"喂一个字节 → 处理一个字节"的形状。
- **34A 已完成**。文件结构：
  - `uart_rx.h`（导师提供）：`RX_FRAME_LEN` / `RX_HEADER` / `RX_TAIL` 宏、
    `uart_rx_t` 结构体（`buffer[RX_FRAME_LEN]` + `count`）、`uart_rx_init` /
    `uart_rx_feed_byte` 两个声明。
  - `uart_rx.c`（学员独立实现）：`uart_rx_init` 用 for 循环清 buffer 并归零 count；
    `uart_rx_feed_byte` 完整搬运第 33 课的五段逻辑，`ctx->` 成员访问无遗漏。
  - `uart_rx_test.c`（学员改造 + 导师清理）：`main` 只剩"声明 ctx → init → 循环喂字节
    → 打印最终 count"。
- 状态归属选择：**C 方案（结构体 + 指针）**，与讲义推荐一致（可测试、可多实例、
  无全局状态）。
- 自查结果（导师实测）：`uart_rx.c` 中 `0xAA` / `0x55` 仅出现在注释、裸 `count` 仅出现在
  注释与打印字符串、裸数字 `3` 零出现——三条硬性约束全部满足。
- 六条用例全部通过，输出与第 33 课完全一致，零警告，exit 0。
  `final count` 现在有意义：成帧用例为 0，半包用例 `AA AA 55` 为 2。
- **构建配置已更新**（经学员同意）：`.vscode/tasks.json` 改为两个任务——
  `build: uart_rx_test (练习)` 为默认（`uart_rx_test.c + uart_rx.c + command.c`），
  `build: main (原工程)` 保留（`main.c + command.c`）。两个任务都实测零警告。
- 待学员自行清理（不影响功能）：`uart_rx.c` 里遗留的骨架提示注释（第 12–13、18–31 行）、
  函数体缩进多出 4 格。
- 后续 34B：① 把 `count` 换成具名状态（`enum`，枚举）；
  ② 讨论 `check_command` 的调用该留在接收模块还是交给调用方（返回值 / 回调 / 队列）；
  ③ 讨论字节转义（byte stuffing）/ 长度字段 / CRC 三种工业解法。

## 6. 下一步路线

**当前阶段：两周冲刺（2026-11-22 → 2026-12-05），目标是扛住针对播放器项目的
第一轮技术面，不是掌握整个项目。完整可勾选清单见 [`SPRINT_14D.md`](SPRINT_14D.md)。**

| 段落 | 天次 | 权重 |
|---|---|---|
| 基础：时钟、GPIO、中断优先级 | D1–D2 | 可砍到半天 |
| 通信：USART3 中断、文本行协议 | D3–D4 | 必拿 |
| 音频流：DAC + DMA 双缓冲 + 环形缓冲 | D5–D8 | 必拿，一天都不能少 |
| 跨芯片：SPI 从机、主循环、OTA | D9–D10 | 可砍到半天 |
| 加固：修死等 + 修临界区 | D11–D12 | 争取，性价比最高 |
| 输出：讲稿、简历、模拟面试 | D13–D14 | 必拿（可压成 1 天） |

每天 6 小时固定切分：读源码 1.5h + 动手 3h + 合屏复述 1h + 写记录 0.5h。
**复述那 1 小时是判断"懂没懂"的唯一硬标准。**

冲刺期明确放弃：FatFs 内部实现、WAV 解析细节、CRC32 查表、触摸校准、字库、
**ESP32 全部 4000 行**、时钟树 PLL 细节、FreeRTOS。

冲刺结束后的长线路线（原三阶段，保留备查）：

- 阶段一（PC 端通信基础）：已完成 7/8，未做「缓冲区满策略」。
- 阶段二（STM32）：原计划 GPIO → USART → 接收中断 → 环形缓冲 → SPI → 定时器 → DMA → DAC；
  冲刺期已覆盖大部分，剩余 SysTick 深入、看门狗（IWDG/WWDG）、低功耗。
- 阶段三（系统能力）：模块接口、数据流、实时性分析、错误处理与日志、
  FreeRTOS、播放器卡顿定位、面试讲解。

## 7. 学习记录

### 学习记录 #31 · 已完成（31A + 31B）

- 本次内容：UART 逐字节接收缓冲区模拟，组帧后调用 `check_command()`。
- 实际完成：31A 独立写出接收循环；31B 加上「满帧即解析」。导师独立复测三组输入
  全部通过（`1 / 2 / 0`），编译零警告，exit code 0。
- 修掉的问题（6 + 1）：`<cstdint>` 应为 `<stdint.h>`、元素类型 `uint16_t`→`uint8_t`、
  缓冲区预填数据→`{0}`、`int count`→`size_t`、`main()` 补返回类型、全局变量→局部变量；
  31B 又把第二参数从 capacity（容量）改成 length（长度）。
- 掌握等级：接收循环与容量检查 **L3**；单帧组帧 **L2**；类型/签名细节 **L2**
  （7 个问题里 6 个靠批改才发现）。
- 错误与薄弱点：`<cstdint>` 当 C 头文件；用 `uint16_t` 存串口字节；缓冲区预填；
  变量习惯写全局；`main()` 省略 `(void)`；曾把 capacity 当 length 传参。
- 概念收获：窄化转换（narrowing conversion）取低位而非饱和；编译期常量能骗过
  `-Wconversion`；编译通过 ≠ 类型安全 ≠ 语义正确。
- 决定：**暂不把 `-Wconversion` 加进 `tasks.json`**，改为需要时手动
  `gcc -Wconversion -fsyntax-only` 体检。
- 下一项任务：第 32 课 连续多帧接收 + 帧间复位。

### 学习记录 #32

- 内容：连续多帧接收、帧间复位（reset）、静默丢弃（silently dropped）与错位（misalignment）。
- 实际完成：状态机雏形跑通。6 字节两帧、无效命令帧两组用例全部通过（导师独立复测），
  零警告，exit 0；复位位置选在解析与打印之后，判断正确。
- 掌握等级：帧间复位 **L3**（位置判断正确、可连续多帧）；缓冲区生命周期 **L2**
  （多余清空 + 硬编码下标，未理解"定长帧必被覆盖"）。
- 错误与薄弱点：用 `buffer[0]=0; buffer[1]=0; buffer[2]=0;` 清空缓冲区——多余、
  硬编码、ISR 中浪费周期，且掩盖了真正的半包问题；帧长判断 `count == 3` 与容量
  判断用 `sizeof` 两种表达并存；溢出策略尚未形成判断。
- 概念收获：错位不报错——丢一个字节后程序照常输出 `Command: 0`，看起来像"命令无效"。
- 下一项任务：第 33 课 帧头/帧尾校验、错位检测与重同步。

### 学习记录 #33 · 已完成

- 内容：丢字节、错位（misalignment）、帧头/帧尾校验、重同步（re-sync）、状态机雏形。
- 实际完成：从"回溯重扫"改为"写入前位置校验"，`i` 单向不回头；三条验收用例
  （正常两帧 / 丢字节 / 前置垃圾字节）全部通过，零警告。导师只在最后删除了一处
  `else`（一个词），其余逻辑与结构均为学员独立完成。
- 掌握等级：帧边界管理与重同步 **L3**；分支语义（互斥 vs 顺序）**L2**
  （最终 bug 出在 `else if` 而非逻辑）。
- 错误与薄弱点：先用"可回退批处理"思路做流式问题（真机 ISR 不可回退）；
  帧尾校验曾漏做；帧头判断误用 `else if` 导致"重置后不再判帧头"；
  缓冲区预填习惯曾复发。
- 概念收获：`if/else if` 互斥、`if/if` 顺序；"先纠正状态再用同一输入重试"
  即错误后重新派发（re-dispatch）；固定帧头协议的假帧头问题。
- 下一项任务：第 34 课 状态机（`enum`）+ 协议健壮性 + 模块化拆成 `uart_rx.c/.h`。

### 学习记录 #33 补充 · 命令码位置的白名单校验（2026-11-13）

- 内容：假帧头（fake header）与校验时机（validation timing）。
- 实际完成：学员自行提出"`AA AA 01 55` 里 `01` 未读出是否可以"，追问方向正确；
  独立尝试两版修复，第一版"覆盖式"失败，第二版功能通过但残留两个缺陷；
  导师落地第三版（位置 1 事前否决）。六条用例全部通过，零警告。
- 掌握等级：发现问题 **L4**（能识别协议层面的信息丢失）；修复实现 **L2**
  （两次都选在"位置 2 事后补救"而不是"位置 1 事前否决"）。
- 错误与薄弱点：**校验时机**——总想在"发现异常的地方"修，而不是"异常发生的地方"拦；
  "覆盖一个格子"不等于"重建帧边界"；`buffer[count-1]` 这类对 `count` 敏感的表达式是隐患；
  修复后未自查日志重复（`Received: 2 bytes` 打印两次）与假帧漏网。
- 概念收获：检查越早，能拦下的越多（1/256 vs 0）；白名单校验的代价是命令码值域受限
  （`0xAA` 不能作命令码），必须写进协议文档。
- 下一项任务：第 34 课 34A——抽出 `uart_rx_feed_byte()`，并决定 `buffer`/`count` 的归属。

### 学习记录 #34A · 模块化拆分（2026-11-13）

- 内容：模块化（modularization）、接口与实现分离、结构体指针传参、构建配置多文件。
- 实际完成：独立实现 `uart_rx.c`，`uart_rx_init` + `uart_rx_feed_byte` 全部到位；
  改造 `uart_rx_test.c` 使 `main` 只剩喂字节；六条用例输出与第 33 课完全一致。
- 掌握等级：模块拆分与状态迁移 **L3**（一次通过，`ctx->` 无误、宏替换无误、
  `uart_rx_init` 正确用循环清空）。
- 错误与薄弱点：`printf("final count")` 写在 for 循环体内，导致每喂一字节打印一次
  （第 2 字节是假帧头，`count` 不变，于是出现两行相同的 `final count: 1`）——
  仍是"打印时机"问题，与第 31 课 `count++` 位置那次的错误属同一类。
  另：`uart_rx.c` 里骨架提示注释未删、函数体缩进多 4 格。
- 概念收获：C 只有值传递，传结构体会复制，改副本对外不可见 → 必须传指针；
  `ctx->count` 即 `(*ctx).count`；`sizeof(uart_rx_t)=8` 含 1 字节对齐填充（padding）；
  `#include` 不会自动编译对应 `.c`，漏文件是链接错误而非编译错误。
- 下一项任务：34B——`count` 换 `enum` 具名状态 + 讨论 `check_command` 的调用层次。

### 学习记录 #34B · 接收模块解耦 + 职责边界（2026-11-13）

- 内容：模块解耦（decoupling）、返回值语义、初始化与复位职责划分。
- 实际完成：
  - `uart_rx_feed_byte` 返回 `int`（1 = 成帧 / 0 = 未成帧），成帧后**不清 `count`**，
    长度交由调用方读取。
  - `uart_rx.c` 依赖归零：只 `#include "uart_rx.h"`，`printf` / `stdio` / `command.h`
    全部移除；错误只计数（`err_count++`）不打印。
  - 解析与打印回到 `main`：应用层做语义，接收层只做组帧。
  - 六条用例全过（零警告），新增多帧累积用例：两次错帧 + 三帧正常，
    `errors` 正确累积为 1 而未被复位抹掉。
- 掌握等级：模块职责划分 **L3**；接口设计（返回值语义）**L2→L3**。
- 错误与薄弱点：
  - 修 `err_count` 被抹掉的问题时，选择"注释掉 `init` 里的清零 + 在 `main` 手动补一行"，
    导致 `uart_rx_init` 名不副实（不初始化 `err_count`）。实测删掉那行补丁后
    `errors` 输出 `4201344`（栈上垃圾值），编译仍零警告 —— **未初始化字段不会报错**。
  - 再次出现"一个函数承担两种语义"的问题：`init` 同时被当作 `reset` 使用。
- 概念收获：
  - `init`（一次性初始化，全字段归零）与 `reset`（复用前清理，只清每帧变量）必须拆开。
  - 跨帧累积量（`err_count`）归 `init` 管，归 `reset` 清就会丢数据。
  - 模块必须自己保证对象任何时刻状态合法，不能依赖调用方补一行来擦屁股。
- 下一项任务：第 35 课——变长帧（长度字段）与协议健壮性取舍；
  以及 `uart_rx.h` 注释风格统一、`count`→`enum` 何时才值得（结论：变长帧时必须）。

### 学习记录 #35B · 状态机接收变长帧（2026-11-13）

- 内容：`switch` 状态机、`enum` 具名状态、变长帧（长度字段）、帧尾重同步（resynchronization）。
- 实际完成：
  - `uart_rx_reset` 增加 `ctx->state = RX_WAIT_HEADER`；`uart_rx_init` 收敛为两句
    （`reset` + `err_count` 归零），buffer 循环改用 `RX_BUF_SIZE`。
  - `uart_rx_feed_byte` 由 if 链改写为五状态 `switch`：
    `RX_WAIT_HEADER / LEN / CMD / DATA / TAIL`，外层 `while (retry)` 支持"同一字节重判"。
  - 十个用例（无参 / 单参 / 四参 / 非法 LEN / 前导垃圾 / 完整帧 / 坏帧尾 / 两帧连发 /
    坏尾后重同步 / 单帧头恢复）全部符合预期，`-Wall -Wextra -Werror` 零警告。
- 掌握等级：状态机建模 **L3**；变长帧组帧 **L3**；重同步策略 **L2**
  （帧尾重判要提示，`LEN` 位也需重判则完全没想到）。
- 错误与薄弱点：
  - 把 `reset` 里的 `ctx->state` 注释掉、改在 `main` 里手动补 —— 与 #34B 完全同类：
    模块职责外推给调用方。关键区分：`count/buffer/state` 属"每帧必清"，
    `err_count` 属"跨帧累积"，两者不能一起被注释掉。
  - `uart_rx_init` 里把 `reset` 干过的事又抄一遍（重复代码，改一处忘一处）。
  - 观测用的 `printf` 写进 `if (uart_rx_feed_byte(...))` 块内：不成帧时一行都不打；
    同时把有副作用的调用塞进 `if` 条件，返回值就再也拿不到了。
  - `ctx->count++` 在 `TAIL` 里依赖"进来时正好是 len-1"这个隐式契约，改为 `= ctx->len`。
  - `retry` 只加在帧尾失败处，导致用例 J 回归（坏尾 `AA` 抢占帧头，真帧头撞到 LEN 位）；
    补上 `LEN` 非法分支的 `retry = 1` 后修复。`K` 通过 ≠ `J` 没坏。
- 概念收获：
  - 状态机 = 用 `state` 显式记录"我在等什么"，取代"用 `count` 反推位置"；
    每个 `case` 只回答三件事：存不存、`count` 变不变、切到哪个状态。
  - `len == RX_MIN_LEN` 时命令码后直接是帧尾；`count == len - 1` 是两处分流共用的唯一判据。
  - 重同步统一规则：**当前位置不可能容纳这个字节，就把它当可能的帧头重判一次**。
  - 修 bug 必然引入回归风险；用例集的价值就是在改完那一刻把退化抓出来。
- 待清理（技术债）：`uart_rx.c` 尾部约 45 行旧 if 链注释可删；`RX_FRAME_LEN` 已无人使用；
  `uart_rx.h` 第 11 行"使用按大端解析"语序错；`command.h` 的 `check_command`
  仍是旧协议（`AA CMD 55`），与 `AA LEN CMD DATA FF` 不兼容。
- 下一项任务：35C——按新帧格式重写命令解析（命令码 + 参数），决定 `check_command` 去留；
  之后是第 36 课接收超时（timeout）。

### 学习记录 #35C · 解析层与协议定义抽取（2026-11-13）

- 内容：解析层（parse layer）、结构体出参、格式交叉校验、共享协议头的抽取。
- 实际完成：
  - 新建 `protocol.h`：帧格式（`RX_HEADER/RX_TAIL/RX_MIN_LEN/RX_BUF_SIZE`）、
    每帧开销 `CMD_FRAME_OVERHEAD`、参数上限 `CMD_DATA_MAX`、命令码与参数长度宏，
    全部集中一处；`uart_rx.h` 与 `command.h` 各自 include，命令码宏从接收层移出。
  - `command.h`：新增 `command_t {cmd, data[12], data_len}` 与 `command_parse`；
    `check_command` 保留并标注"旧三字节协议，待淘汰"（`main.c` 还在用）。
  - `command_parse` 实现完成：三层防御（空指针 / 长度下限 / 长度上限）+
    格式三验（帧头、帧尾、`buf[1] == len`）+ 参数长度上限 + 字段拆分。
  - 十条直接解析用例 + 四条端到端用例（字节流→成帧→解析，含前导垃圾）全通过，零警告。
- 掌握等级：解析层实现 **L3**（一次改对，逻辑完整，防御齐全）。
- 错误与薄弱点（全部是语法/语言细节，非设计问题）：
  - 自造宏名 `CMD_MIN_LEN` / `CMD_MAX_LEN`（实际为 `RX_MIN_LEN` / `RX_BUF_SIZE`）。
  - `buf[1] = len` 把比较写成赋值；因 `buf` 是 `const`，编译器报
    `assignment of read-only location`。
  - `if (size_t n = ...)` 是 C++ 写法，C 不允许在 `if` 条件内声明变量；
    且即使能编译，`n` 的作用域只到括号结束，后面用不了。
  - `size_t n = len - CMD_FRAME_OVERHEAD && n > CMD_DATA_MAX`：`&&` 优先级高于 `=`，
    实际变成给 `n` 赋一个布尔值；拆成"声明"和"判断"两句后自动消失。
  - 未意识到 `size_t` 减法下溢（underflow）：`len < 4` 时 `len - 4` 会绕成极大值。
    本次被后面的上限检查兜住，属侥幸。
- 概念收获：
  - 分层防御：接收层已保证帧合法，解析层仍要自己校验一遍 —— 因为它可能被别人调用，
    不能把正确性寄托在调用方身上。成本是三次比较。
  - 自描述帧的价值：长度字段可以交叉验证（`buf[1]` 与实参 `len`），不一致即判坏帧。
  - 参数必须复制进 `out->data`，不能外借 `rx.buffer` 的指针 —— buffer 会被下一次接收覆盖。
  - `sizeof(command_t) = 20`（1 + 12 + 3 字节填充 + 4），对齐规则再次出现。
  - **一行只干一件事**，能同时消灭优先级错误和作用域错误。
- 待清理（技术债）：`uart_rx.c` 尾部旧 if 链注释；`command.h` 的 `check_command`；
  `protocol.h` 里 `CMD_VOL_ARG_LEN` / `CMD_TOUCH_ARG_LEN` 尚未被使用。
- 下一项任务：35D——应用层分发（`switch (cmd.cmd)` + 参数长度校验 + 大端转 `uint16_t`，
  触摸坐标 `01 2C 00 64` → `(300, 100)`）；之后是第 36 课接收超时（timeout）。

### 学习记录 #35D · 应用层分发与端序（2026-11-13）

- 内容：应用层（application layer）、命令分发、参数语义校验、大端（big-endian）解析。
- 实际完成：
  - 新增 `app.h` / `app.c`：`int app_handle(const command_t *cmd)`，
    内部 `switch (cmd->cmd)` 分发，无参命令六个 `case` 合并共用一条校验 + 一个动作分支。
  - 辅助函数 `read_be16`（大端拼字节）与 `name_of`（命令码转名字，供打印）。
  - 参数语义校验按命令逐个做：无参命令必须 `data_len == 0`，
    `CMD_VOL` 必须 `== CMD_VOL_ARG_LEN`，`CMD_TOUCH` 必须 `== CMD_TOUCH_ARG_LEN`。
  - 九帧端到端（正常 4 + 语义非法 5）全部符合预期，`frames=9 errors=0`，零警告。
- 掌握等级：应用层分发 **L3**；参数语义校验 **L3**；端序处理 **L3**
  （一次写对 `read_be16` 调用与偏移）。
- 错误与薄弱点：
  - 留 TODO 未实现 `CMD_TOUCH` 时，`read_be16` 无人调用 → `-Werror=unused-function`
    直接编译失败。严格编译不允许“以后会用到”的死代码。
  - `case CMD_TOUCH:` 缩进比同级其它 `case` 多 3 格（纯风格问题）。
- 概念收获：
  - 三层职责：接收层管“是不是一帧”，解析层管“帧格式是否自洽”，应用层管“这条命令合不合法”。
    九帧测试里后五条都是 `parse ok` + `[reject]`，正好体现分工。
  - 协议规定大端，STM32 是小端 CPU：**不能用 `*(uint16_t *)p` 强转**，
    既会读反，又可能因地址未对齐在 Cortex-M0 上触发 HardFault。
    逐字节拼接 `(p[0] << 8) | p[1]` 与 CPU 端序无关。
  - C 的 `case` 标签后不能直接跟变量声明，需用 `{ }` 把分支包成一块。
  - 端序错误不报错、只出错值：`&data[1]` 读出的 `2C 00` 是 11264 而非 100。
- 待清理（技术债）：`uart_rx.c` 尾部旧 if 链注释；`command.h` 的 `check_command`；
  `tasks.json` 的练习构建任务尚未包含 `app.c`（当前只能命令行手动加）。

## #35E 构建接入 + 技术债清理（2026-11-13）

- 本次内容：把 `app.c` 接进 VS Code 构建任务；清理前几轮留下的注释与格式债。
- 改动：
  - `tasks.json` 练习任务加入 `app.c`，`Ctrl+Shift+B` 可直接编译三层完整链路。
  - `uart_rx_test.c`：成帧后调用 `app_handle`（否则编进来的 `app.c` 白编），
    并恢复 `final count/errors` 输出（`err_count` 是唯一能看出“发生过重同步”的信号）。
  - `uart_rx.c`：删掉骨架期写的祈使句注释，改成描述实际行为；
    `RX_WAIT_LEN` 的注释点明“长度是外部输入，先范围校验再采信”。
  - `app.c`：`case CMD_TOUCH:` 缩进归位，删多余空行。
  - 三个头文件 `#endif` 统一带宏名注释。
- 复核结论：`RX_FRAME_LEN`、`uart_rx.c` 尾部旧 if 链注释在这之前就已清理，
  实际债比清单少；`check_command` 因 `main.c`/`command_test.c`/`struct_test.c` 仍在用，
  保留并标注“旧三字节协议，待淘汰”，不动原工程。
- 验证：练习构建（含 `app.c`）、原工程构建、`-Wconversion` 体检全部零警告；
  回归 接收层 10 例 + 解析层 10 例 + 应用层 9 帧 逐字与上轮一致。
- 提交：`22014d7`，本地领先远程 3 个提交（未 push）。
- 下一项任务：第 36 课——接收超时（timeout）：半帧断流时如何复位、定时器如何配合；
  之后是把三层接到 STM32 的 UART 中断上。

## 第 36 课讲义已备好（2026-11-15）

- `LESSON_36.md` 已写好并**在本机实跑验证**：参考实现零警告通过，7 条验收用例输出逐字一致
  （另加 `-Wconversion` 体检，同样零警告）。
- **实现代码留给学员自己写** —— 讲义只给接口契约、设计决策理由和验收标准。
- 本课主题：接收超时（半帧断流复位 + tick 溢出安全比较）。
- 讲义里记录的实测踩坑：判断"半帧在途"**必须用 `state` 而不是 `count`**。
  原因：成帧后 `count` 仍等于帧长（要等调用方读完才 `reset`），
  用 `count == 0` 会把"刚收完一帧"误判成断流并清空 buffer。
  验收用例 7 专门覆盖这个窗口。
- 下一项任务：**学员自己实现** `uart_rx_timeout_test.c` + 接收层的超时三处改动，
  跑通 7 条用例后再进第 37 课（接 STM32 UART 中断 + SysTick）。

## STM32-01 · 第 6 章《什么是寄存器》自测题批改（2026-11-29）

- 讲义：`LESSON_STM32_01.md`（含 7.1 批改节）。
- 学员作答 5 题，判定：**1.5 / 5**（Q1 半对、Q2/Q3 方向对、Q4/Q5 未答出）。
- 错因分类（重要，不是同一类问题）：
  - Q1：C 语言层面理解不完整 —— 不知道 `->` 在编译期就被算掉、不产生指令。
  - Q2 / Q3 / Q5：**手册阅读 + 硬件直觉**不足，答案不在 C 里。
    Q5 尤其典型：答案（位表标 `w`、「只能写入」）已在他自己截的图里，但没读出来。
- 已讲清的知识点：
  - Q2 —— 非对齐地址 + 设备内存（Device memory）→ UsageFault → HardFault；编译器不检查地址合法性。
  - Q3 —— 漏中间成员导致后续偏移整体前移 4 字节，`LCKR` 从 0x18 变 0x14 与 `BRR` 重叠。
  - Q4 —— 原子性（atomicity）、丢失更新（lost update）、`BSRR` 单指令 vs 读-改-写三步。
  - Q5 —— 只写寄存器读回未定义值；`BSRR |= x` 是经典错误（且"有时候能跑"）。
- 能力矩阵变化：寄存器/地址映射概念 L1→L2（能推导地址，未独立验证）；手册阅读仍 L1。
- 待验证（需板子）：改 `PERIPH_BASE` 触发 HardFault，看 `CFSR` 的 UNALIGNED 位（bit 24）。
- 下一项任务：写 `reg_map_test.c`，跑通 5 条用例（含专抓教材 `uint16_t LCKR` 错误的那条）。

## STM32-02 · `reg_map_test.c` 交付验收（2026-11-30）

- 成果：`reg_map_test.c` 12 条用例，严格参数（`-std=c11 -Wall -Wextra -Werror -g`）
  编译零警告，`12/12 passed`，`RUN_EXIT=0`。
- 覆盖范围：7 条 `offsetof`（CRL→LCKR，0x00–0x18）+ `sizeof GPIO_TypeDef`(28)
  + **`sizeof LCKR`(4)** + 三条位操作（清 bit[3:2] → 写 `0b10` → bit20 取反）。
- 过程记录（比结果重要）：
  - 第一版只有 8 条（7 偏移 + `sizeof` 结构体），**8/8 全绿**。
    把 `LCKR` 改成 `uint16_t`（教材的错误写法）后，**仍然 8/8 全绿** —— 靶子打不中。
  - 原因：结构体末尾填充（padding）。`uint16_t LCKR` 落在 24–25，补齐到 28；
    `offsetof(LCKR)` 仍是 0x18（它是最后一个成员），`sizeof` 结构体仍是 28。
    **只有 `sizeof(LCKR)` 能看见这个错误。**
  - 补齐后重测：`uint16_t` 版本仅 `sizeof LCKR` FAIL，其余 11 条全 PASS。
- 已纠正：`set bit20` → `toggle bit20`（`^` 是取反，与 `BSRR` 的 set 语义不同）。
- 交付纪律：负向验证用的临时用例（期望值 `0x44544449`）必须在交付前删除；
  曾遗留导致 `12/13 passed` + `exit 1`。
- 遗留（未强制）：`crl |= (0x2u << bits_pos)` 仍是字面量；
  `_Static_assert` 只锚了 3 条（CRL/BRR/LCKR），中间 4 个成员无编译期保证。
- 能力矩阵变化：STM32 寄存器与标准库基础 **L1–L2 → L2**（能独立验证布局，未上板）。
- 下一项：第 12 章 GPIO 输出点亮 LED（需板子 + DAP；调试器仍 L1，是当前最大瓶颈）。

## STM32-03 · 第 12 章 调试器实操（2026-12-02）

- 环境：Keil 5.14 + ARMCC 5.05，CMSIS-DAP，工程
  `Desktop\no.1\12-GPIO输出—使用固件库点亮LED灯`（与资料盘例程 diff 一致）。
- 完成内容：断点设置、`F10`/`F11`/`Shift+F11`、Watch 1、Registers、局部变量作用域。
- **实测数据（亲眼验证，非推算）**：
  - 复位后 `GPIOB->CRL = 0x44484444`（**注意不是 0x44444444**，PB4 字段为 8，见下方 JTAG 条目）
  - 开时钟后 `RCC->APB2ENR = 0x00000008`（bit3 = GPIOB）
  - `GPIO_Init` 内 `currentmode = 0x03`（CNF=00 推挽 + MODE=11 50MHz）
  - `pos` 在 for 循环中从 `0x01` 爬升，命中 PB5 那轮才变为 `0x14`
- 讲解要点：
  - `<cannot evaluate>` 的成因：停在调用方，`GPIO_Init` 栈帧已销毁，局部变量不在作用域。
  - `pos` 复用两种含义（`1<<pinpos` 位掩码 → `pinpos<<2` 寄存器字段偏移），SPL 可读性缺陷。
  - 在 `stm32f10x_gpio.c:208` 下断点可跳过 5 轮空转循环，只命中匹配引脚那一次。
- 自我纠错：曾把「`pos` 第一次是 `0x14`」讲成结论，实为爬升到 `0x14`，已更正。
- 能力矩阵：调试器断点/单步 **L1 → L2**。
- 待确认：三次 `GPIO_Init` 结束后 `GPIOB->CRL` 应为 `0x44344433`（学员尚未回报终值）。
- **PB4 = 0x8 的归因（重要，含一次纠错）**：
  - 学员实测终值 `GPIOB->CRL = 0x44384433`，与预期 `0x44344433` 只差 bit[19:16]：`4 → 8`。
  - 即 PB4 从「浮空输入（0b0100）」变成「上拉/下拉输入（0b1000）」。三个 LED 引脚全部正确。
  - `grep` 整个 `User` 目录无 `GPIO_Pin_4`，非用户代码所致。PB4 = **NJTRST**（JTAG 复位引脚）。
  - **纠错**：曾推测「开时钟后 JTAG 默认配置才生效」，被实测否证 ——
    第 31 行断点停住时与 `F10` 越过该行后，`GPIOB->CRL` **均为 0x44484444**。
    正确结论：JTAG 对 PB4 的接管发生在芯片复位阶段，早于任何用户代码，与 GPIOB 时钟开关无关。
  - 方法论教训：硬件上的因果推断必须先实测再下结论；「前后各读一次」是正确做法。
  - 延伸（待用 PB3/PB4/PA15 时必踩）：需开 `RCC_APB2Periph_AFIO` 并调
    `GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE)`，只关 JTAG 保留 SWD，不会锁死调试器。
  - 注：`AFIO->MAPR` 的 `SWJ_CFG[26:24]` 为只写位，读回恒为 0，**不能**用它来验证 JTAG 是否使能。
  - 闭环实测：开时钟前 `GPIOB->ODR = 0x00000010`（仅 bit4 = 1）。
    与 `CRL[19:16] = 8`（CNF=10）合起来，完整确认 PB4 = **上拉输入**。
    结论：F1 的「上拉输入」= CRL 的 CNF=10 **加** ODR 对应位=1；JTAG 的复位配置
    在效果上等价于对 PB4 执行一次 `GPIO_Init(..., GPIO_Mode_IPU)`。
- 下一项：第 11 章 从零自建库函数工程 + 点灯（不使用野火现成模板）。

## STM32-04 · 第 11 章 从零新建库函数工程（2026-12-02）

- 成果：`Desktop\learning\stm32\Template` 工程自建完成。
  4 组 26 文件（Startup 1 / CMSIS 1 / FWlib 23 / User 2），`F7` = 0 Error 0 Warning，
  下载成功，**PB5 LED 点亮**。
- 可复用的配置基线（换工程照抄这四行）：
  - `Device` = STM32F103VE
  - `Define` = `USE_STDPERIPH_DRIVER,STM32F10X_HD`
  - `IncludePath` = `..\Libraries\CMSIS;..\Libraries\STM32F10x_StdPeriph_Driver\inc;..\User`
  - `Optim` = `-O0`，勾 `Use MicroLIB` + `Create HEX File`
- 三次故障与根因（都有排查价值）：
  1. **25 Errors**：魔术棒 Define 与 IncludePath 全空 → 宏未定义导致 `stm32f10x_conf.h`
     里 23 个 `#include` 全失败，一处根因引发 25 条报错。
  2. **Flash Download failed - Target DLL has been cancelled**：
     `<Driver>` 仍是 `UL2CM3.DLL`（ULINK2），实际硬件是 CMSIS-DAP。
  3. **SWD/JTAG Communication Failure**：驱动改对后仍失败，根因是 uvoptx 的
     `TargetDriverDllRegistry` 缺 `CMSIS_AGDI` 条目，即缺 `-P00`（Port=SW，`01` 才是 JTAG）。
  2、3 两处由 AI 直接改工程文件（`.bak` 备份留底），学员未参与判断，故不计入能力升级。
- 代码错误（编译器抓不到的一类）：`GPIO_SetBits` 写成点灯，实为输出高电平 = 灭。
  共阳极接法需 `GPIO_ResetBits`。**语法完全合法，0 error 0 warning，只是硬件行为反了。**
- 新增工具链认知：VS Code Keil Assistant 只是外壳，实际调
  `UV4.exe -b/-r/-f <uvprojx> -j0 -o <log>`；所有配置来自 uvprojx/uvoptx。
  **UV4 单实例**：Keil 界面开着同一工程时，命令行会复用内存中的旧配置（退出码 20）。
- 附带问题：main.c 中文注释在 Keil 里乱码（文件 UTF-8 / Keil 默认 GBK），不影响编译。
- 能力矩阵：STM32 寄存器与标准库基础 保持 **L2**，描述更新为「能从零搭建工程并点灯」。
- 下一项：第 12 章软件分层（`bsp_led.h` / `bsp_led.c` / `main.c`），三灯同时点亮。

## STM32-05 · 第 12 章 软件分层 + 位掩码（2026-12-02）

- 成果：`Template\User\` 三文件分层，`bsp_led.c` 14 行。
  `main.c` 只调 `LED_Init()`，不含任何 `GPIO_` 调用。
  **三个灯（PB0 / PB1 / PB5）同时亮**，`GPIOB->CRL = 0x44384433`。
- 本课新知识（此前未教，补讲后才动手）：
  - `GPIO_Pin_x` 是**位图不是编号**：Pin_0=0x01、Pin_1=0x02、Pin_5=0x20，或起来 = `0x23`。
  - `GPIO_Init` 内部 `for (pinpos=0..7)`：`pos = 1<<pinpos`，
    `(GPIO_Pin & pos) == pos` 判命中，命中才写 CRL 的 `pinpos<<2` 四位。
    **一次调用配 N 个引脚，N 由掩码里有几个 1 决定。**
  - `|` 是按位或（合并位），`||` 是逻辑或（只得 0/1），两者不可混。
  - **宏必须加外层括号**。实测：`~BAD=0xFFFE` vs `~GOOD=0xFFFC`；
    `BAD<<4=0x0021` vs `GOOD<<4=0x0030`（文本替换的优先级陷阱）。
- 反汇编佐证（armcc 5.05，`fromelf --text -c`）：
  - `MOVS r0,#0x23` —— 掩码是编译期常量，运行时无"合并"动作。
  - 结构体入栈：`STRH [sp,#0]`(Pin) / `STRB [sp,#3]`(Mode) / `STRB [sp,#2]`(Speed)，
    印证第 6 章 `offsetof` 是实物。
- 踩坑（又一类"不报错"）：`LED_PIN_ALL` 里把 `GPIO_Pin_5` 注释掉，
  编译 0 error 0 warning，只有两灯亮。**语法合法 ≠ 行为正确。**
  判据：`CRL` 的 bit[23:20] 是 `4` 还是 `3`。
  同期误判：我曾据 mtime 提前下结论说"未重编"，实际是检查早于构建（20:24:55 vs 20:25:20），
  教训是**核对时间戳要取当前时间做分母，别用前后两次快照推断**。
- 新工具链基线（可复用，换工程照抄）：
  - VS Code + `marus25.cortex-debug` + EIDE 自带 `gcc_arm`(gdb 16.3) + `openocd 0.12.0`
  - `launch.json`（`Project\.vscode\`）：`servertype=openocd`、
    `serverpath`→openocd.exe、`searchDir`→`share/openocd/scripts`、
    `configFiles=[interface/cmsis-dap.cfg, target/stm32f1x.cfg]`、
    `gdbPath`→arm-none-eabi-gdb.exe、`svdFile`→`STM32F103xx.svd`、`runToEntryPoint=main`
  - 连通性独立验证：`openocd -c "init; targets; flash probe 0; exit"`
    → `DPIDR 0x1ba01477` / `device id 0x10036414` / `flash 512 KiB`
  - 坑：`no response from gdb` = 插件找不到 gdb（需显式给路径，gdb 不在 PATH）；
    OpenOCD 独占 DAP，与 Keil 调试不能同时开；停止调试必须 `Shift+F5`，否则 3333 端口残留。
- 知识点（gdb 与宏）：`GPIOB->CRL` 在 gdb 里求值失败 —— **宏在预处理阶段就消失，
  调试信息里没有 `GPIOB` 这个名字**。替代写法 `*(unsigned int *)0x40010C00`。
  这是第 6 章「`->` 不产生指令」的直接后果。
- 能力矩阵：调试器断点/单步保持 **L2**（描述改为双工具链）；
  STM32 寄存器与标准库基础保持 **L2**（描述加「能用位掩码一次配多引脚」）。
  未升 L3 的理由：`launch.json` 由 AI 写、故障判据由 AI 给，不是独立定位。
- 遗留（未强制）：`main.c` 第 1 行 `#include "stm32f10x.h"` 冗余（`bsp_led.h` 已含）。
- 下一项：第 13 章 GPIO 输入（按键检测，含消抖）+ 第 16–19、21 章（P2 主战场）。

## STM32-06 · 第 8 章 用寄存器点亮 LED（2026-12-03，补记）

- 教材第 8 章例程只有 4 个文件（`main.c` + 精简 `stm32f10x.h` + 启动文件 + 工程），12 行、零库函数调用。
- 裸地址写法：`*(volatile unsigned int *)(0x40021000+0x18) |= (1u<<3)` 开时钟，
  `*(volatile unsigned int *)(0x40010C00+0x00)` 清 4 位再写 `0x1`。
  缺 `volatile` 在 `-O0` 下无碍，开优化会被当死代码删掉。
- 地址认知：GPIOA `0x40010800` / GPIOB `0x40010C00` 相差 `0x400`；手册写的"偏移 0x00"是相对各自
  基地址。**GPIOA 与 GPIOB 是两块独立外设，不是同一寄存器的 bit0–3 与 bit4–7**；每个端口自己的
  CRL 管 0–7 脚、CRH 管 8–15 脚。
- 四种输出模式（通用/复用 × 推挽/开漏）：点 LED 用 `00` 通用推挽；I2C/多设备共享线用开漏；
  复用模式下写 ODR 无效，引脚由外设接管。
- **字面量坑（编译零警告）**：`1111u` 是十进制 1111（`0x457`），`0101u` 是八进制 65（`0x41`）。
  实测 `CRL &= ~1111u` 会把 PB0/PB1/PB2 三个引脚的配置一起清掉；`0x41` 低 4 位碰巧是
  `0001`，所以灯还能亮——"现象正确、代码是错的"典型样本。C 无二进制字面量，统一用十六进制。
- 新寄存器：`BRR`（偏移 `0x14`）写 1 清零，`BSRR` 写 1 置位，单条写指令原子完成，
  避开 `&= ~` / `|=` 读-改-写期间被中断打断而丢失更新的风险。
- 混色（共阳极，低电平亮）：PB0+PB1 = 黄，PB0+PB5 = 品红，PB1+PB5 = 青，全亮 = 白（偏青绿）；
  两个灯只能混出二次色，纯白需要三色 + 调亮度（PWM，后续章节）。
- 未回报最终上板结果，故不升级能力矩阵。

## STM32-07 · 第 13 章 GPIO 输入—按键检测（2026-12-15）

- 工程 `stm32\13_Key`：从 `Template` 复制，改名三处（`eide.yml` 的 `name`、uvprojx 的
  `OutputName`、`launch.json` 的 `executable`），`.vscode` 配置原样复用；旧的 `build/` 先清掉再编。
- 引脚与电路：KEY1 = PA0，KEY2 = PC13（GPIOC 时钟位 `APB2ENR` bit4，PC13 属于 **CRH**）。
  板载外部下拉电阻，松开读 0、按下读 1（`KEY_ON = 1`），因此配 **`GPIO_Mode_IN_FLOATING`**
  ——有外部电阻就不开内部上下拉，避免两个电阻互相分压。
- `Key_Init()`：一次开两个时钟（`RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC`），
  同一结构体改 `GPIO_Pin` 后调两次 `GPIO_Init` 分别写 GPIOA 与 GPIOC。
- 错误：同一 `bsp_key.c` 里残留骨架 `Key_Scan(void)` 又新写了 `Key_Scan(GPIO_TypeDef*, uint16_t)`
  → armcc(247) `function "Key_Scan" has already been defined`；删掉旧函数即解决。
- 消抖实现：读到按下 → 延时 10ms → 再读确认 → `while` 等松手 → 返回 1；延时为空循环
  `Key_DelayMs`，循环变量必须 `volatile`（否则 `-O2` 下整段被优化掉）。
- 上板现象：KEY1 三灯全亮（`GPIO_ResetBits`）、KEY2 三灯全灭（`GPIO_SetBits`），通过。
- 自测回顾：`GPIO_Pin_x` 是位图（Pin_0=0x01、Pin_1=0x02、Pin_5=0x20，或起来 = `0x23`）；
  `ResetBits` 背后是 `BRR` 写 1 清零，`SetBits` 背后是 `BSRR` 写 1 置位。
- 待改进：`GPIO_Speed` 未填（输入模式无影响，改输出模式会漏）；`bsp_key.c` 里残留旧 TODO 注释。
- 学员决定（12-15）：**暂不做移植考虑**，头文件宏、散写 `GPIOA`/`GPIO_Pin_0` 不再作为问题项。
- 能力矩阵：STM32 寄存器与标准库基础保持 **L2**（描述补「GPIO 输入 + 软件消抖」）。
  未升 L3 理由：消抖模板由 AI 给出，重复定义问题也是 AI 先指出。
- 下一项：第 15 章启动文件详解（只读），随后进 P2（第 16–19、21 章）。

## STM32-08 · 第 15 章 启动文件详解（2026-12-16）

- 讲义：`stm32\LESSON_STM32_04.md`。只读章，不写代码。
- 核心：复位后硬件只做两件事——从 `0x00000000` 取第一个字装入 **MSP**（主栈指针），
  从 `0x00000004` 取第二个字装入 **PC**。所以向量表第 1 格必须是栈顶 `__initial_sp`，
  第 2 格必须是 `Reset_Handler`。
- 本工程实测（map/hex）：`__Vectors = 0x08000000` 大小 `0x130`（76 个入口）、
  `Reset_Handler = 0x08000145`（最低位 1 = Thumb 状态）、`__initial_sp = 0x20000400`。
- 栈顶算法：RAM 起始 `0x20000000` + `Stack_Size 0x400`（1KB）= `0x20000400`。
  栈向下增长（满减栈），栈指针必须给**最高地址**；若误填 `0x20000000`，
  第一次压栈即 `SP = 0x1FFFFFFC` 越界 → HardFault → 掉进 `HardFault_Handler` 的 `B .` 死循环。
- `Reset_Handler` 四步：`LDR R0,=SystemInit; BLX R0` → `LDR R0,=__main; BX R0`。
  `__main` 是 ARM 库的 C 环境启动器（拷 `.data` 初值、清 `.bss`、建堆栈），
  不是用户 `main()`；跳过它全局变量初值会是随机值。先调 `SystemInit` 是因为
  `SystemCoreClock` 等后续一切依赖时钟已配好。
- `[WEAK]` 机制：启动文件为 60 多个中断挂了弱定义 `B .`，C 里写同名强定义即可覆盖；
  名字拼错一位就链接到默认死循环。例：`EXTI0_IRQHandler`。
- 自测反馈：五题初次答"不会"，用比喻+图示重讲后，能答出"`0x20000000` 是 RAM 起始地址，
  不是栈顶"，并在提示下推出越界后果。
- 附带修复：`eide.yml` 的 `name` 改回与产物一致（EIDE 会以 uvprojx 工程名为准输出
  `Template.axf`，`launch.json` 的 `executable` 须与之一致，否则 gdb 加载失败报
  `Could not start gdb, no response from gdb`）。

## STM32-09 · 第 16 章 RCC 配置系统时钟（2026-12-16）

- 讲义：`stm32\LESSON_STM32_05.md`；工程 `stm32\16_RCC`（从 13_Key 复制，
  放入野火 `bsp_clkconfig.c/h`，登记进 eide.yml 与 uvprojx 的 User 组）。
- 时钟树：HSE 8MHz → PLL ×9 → SYSCLK/HCLK 72MHz；APB2 ÷1 = 72MHz；**APB1 ÷2 = 36MHz**（上限 36M）。
  上电默认内部 HSI 8MHz（不准），`SystemInit()` 在进 `main` 前已切到 HSE+PLL。
- `SetSysClockTo72` 六步：`RCC_DeInit` → 开 HSE 并等 `HSERDY` → Flash 预取 + `Latency_2`
  → 配 AHB/APB2/APB1 分频 → `PLLConfig(HSE_Div1, Mul_9)` → 开 PLL 等 `PLLRDY`
  → `SYSCLKConfig(PLLCLK)` 并读 `SWS` 确认切换完成。
  `CR` 里 ON 是请求、RDY 是就绪；`CFGR` 里 SW 是请求、SWS 是当前实际。
- 关键坑：72MHz 不设 Flash 等待周期会 HardFault；HSI 进 PLL 必须先 ÷2，
  最高 `4×16 = 64MHz`，到不了 72MHz，故必须用外部晶振。
- `HSE_SetSysClock` 第一句 `RCC_DeInit()` 会复位所有外设时钟（含 GPIOB），
  所以**时钟配置必须写在 `LED_Init()` 之前**，写反灯不亮且无报错。
- 自测 5 题全对：APB1 超上限、HSI÷2 最高 64M、不设等待周期进 HardFault、
  SW/SWS 区别、时钟没配对导致串口波特率差 9 倍乱码。
- 实测验证（VS Code Watch 读 `*(unsigned int*)0x40021004`）：
  - `RCC_PLLMul_2`（16MHz）→ `0x0001040A`（PLLMUL=0000 表示 ×2，不是关闭）
  - `RCC_PLLMul_9`（72MHz）→ `0x001D040A`（多出 `0x1C0000` = `0111 << 18`）
  - 拆位：`SW=SWS=10`(PLL)、`PLLSRC=1`(HSE)、`PPRE1=100`(÷2)、`PPRE2=000`(÷1)。
- 调试小坑：Watch 窗口只收 C 表达式，把 `p/x` 写进去报
  `<var-create: unable to create variable object>`；`p/x` 是 gdb 命令，应写在调试控制台，
  Watch 里只写 `*(unsigned int*)0x40021004`。
- 遗留：`Delay()` 为软件空循环，16MHz 与 72MHz 的闪烁倍率仅定性观察，未精确计时；
  第 19 章 SysTick 解决。
- 能力矩阵：「STM32 寄存器与标准库基础」仍 **L2**，描述补「RCC 时钟树 + CFGR 验证」。
- 下一项：第 17 章 中断（NVIC + 优先级分组），随后第 18 章 EXTI（可把 KEY1/KEY2 改成中断触发）。

## STM32-10 · 第 17 章 STM32 中断应用概览（2026-12-17）

- 讲义：`stm32\LESSON_STM32_06.md`。本章无配套例程，验证靠软件触发。
- 概念：异常 = 中断；系统异常 8 个（编号负数，`SysTick_IRQn=-1`、`HardFault_IRQn=-13`）、
  外部中断 60 个（编号从 0 起，`EXTI0_IRQn=6`）；Reset/NMI/HardFault 优先级硬件定死，其余可编程。
- NVIC（Nested Vectored Interrupt Controller，嵌套向量中断控制器）基址 `0xE000E100`，
  常用寄存器：`ISER[n]` 使能、`ICER[n]` 失能、`IP[n]` 优先级、`STIR` 软件触发。
  通道号 n 的算法：`ISER[n>>5] |= 1u << (n & 0x1F)`；`IP[n]` 每通道 1 字节、F103 只用高 4 位。
- 优先级：数值**越小越高**；4 位按分组拆成抢占（preemption）+ 子优先级（sub），5 组
  （组号 = 抢占位数，子位数 = 4 - 组号）；由 `SCB->AIRCR` 的 `PRIGROUP[10:8]` 决定；
  `NVIC_PriorityGroupConfig()` 全程序只调一次（放 main 开头）。
- 写 IP 公式：`((preempt << 子位数) | sub) << 4`；`NVIC_Init` 内部先从 AIRCR 反推分组再算。
- 自测批改：Q1 ✓（Group2、抢占3、子2 → 高 4 位 0xE，实际字节 0xE0）；Q2 ✓（A 先、B 不能打断）；
  Q3 前半 ✗——误以为"抢占相同、子优先级更高就能打断"，实际**子优先级不能抢占，只能排队**；
  后半 ✓（抢占 3 数值更大 = 更低，不能打断）。已用"推门插队 vs 门口排队"重讲。
- 工程 `stm32\17_Interrupt`（从 16_RCC 复制，产物仍 `Template.axf`）：
  - 软件触发验证：`NVIC_PriorityGroupConfig(Group_2)` + `NVIC_Init(EXTI0_IRQn, 抢占1, 子1, ENABLE)`
    + 主循环 `NVIC->STIR = EXTI0_IRQn;`（STIR 标 `__O` 只写，只能整体赋值）
    + `stm32f10x_it.c` 写 `EXTI0_IRQHandler` 翻转 PB0（`GPIOB->ODR ^= GPIO_Pin_0`）。
  - 嵌套演示：EXTI0 抢占 2（亮 PB0、内部写 STIR 触发 EXTI1、延时、灭 PB0），
    EXTI1 抢占 1（亮 PB1、延时、灭 PB1）。抢占 1 < 2 → PB1 在 PB0 亮着时闪（嵌套成功）；
    改成抢占 3 → PB0 灭后 PB1 才闪（只能挂起排队）。演示用 ISR 内延时，非正常写法。
  - 寄存器对照：`NVIC->IP[6]=0x80`、`NVIC->IP[7]=0x40`（0x40 < 0x80 更高）、`NVIC->ISER[0]=0xC0`。
  - 学员回报"实验好了"（未细述现象）。
- 能力矩阵：「STM32 寄存器与标准库基础」仍 L2，描述补「NVIC 配置 + 优先级分组 + 中断嵌套验证」。
- 下一项：第 18 章 EXTI 外部中断（PA0 真实上升沿触发，把 13_Key 的轮询按键改成中断）。

## STM32-11 · 第 18 章 EXTI 外部中断（2026-12-17）

- 讲义：`stm32\LESSON_STM32_07.md`；工程 `stm32\18_EXTI`（从 17_Interrupt 复制，清旧 build）。
- 链路：`PA0 → AFIO 选线 → EXTI 边沿检测 → EXTI_IMR 屏蔽 → EXTI_PR 挂起 → NVIC → ISR`。
- 五步配置（`User\bsp_exti.c`，`EXTI_Key_Config()`）：
  ① 开时钟 `RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO`（AFIO 时钟最易漏）；
  ② PA0 配 `GPIO_Mode_IN_FLOATING`（板上已有外部下拉）；
  ③ `GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0)` → 写 `AFIO_EXTICR1` 的 EXTI0[3:0]=0000；
  ④ `EXTI_Init`：`EXTI_Line0` + `EXTI_Mode_Interrupt` + `EXTI_Trigger_Rising` + `EXTI_LineCmd=ENABLE`；
  ⑤ NVIC：`NVIC_PriorityGroupConfig(Group_2)` + `EXTI0_IRQn`（抢占 1、子 1、ENABLE）。
- ISR（`stm32f10x_it.c`）：`EXTI0_IRQHandler` 内 `EXTI_GetITStatus(EXTI_Line0) != RESET` →
  `GPIOB->ODR ^= GPIO_Pin_0` 翻转 PB0 → **`EXTI_ClearITPendingBit(EXTI_Line0)` 手动清挂起位**。
  与第 17 章 STIR 触发的区别：STIR 挂起位在 NVIC，进 ISR 硬件自动清；真实 EXTI 的 PR 位必须软件清，
  不清则退出后立刻重进，现象像卡死。
- `main.c`：只 `LED_Init(); EXTI_Key_Config();`，`while(1)` 空转——中断替代轮询。
- 关键事实：EXTI 共 20 条线（0~15 给 GPIO，16~19 给 PVD/RTC/USB/以太网）；同号线只能挂一个端口
  （PA0 与 PB0 不能同用 EXTI0，第二个键须换线，PC13 → EXTI13 → `EXTI15_10_IRQn`）；
  边沿选择：按下 0→1 用 Rising；`EXTI_PR` 写 1 清除；中断内不放 Delay，消抖应置标志交主循环。
- 学员回报「实验后效果符合预期」（KEY1 按一下 PB0 翻转、按住 3 秒只翻一次）。
- 能力矩阵：「STM32 寄存器与标准库基础」仍 L2，描述补「EXTI 外部中断链路 + 清 PR 标志」。
- 下一项：第 19 章 SysTick 系统滴答定时器（把软件空循环 Delay 换成微秒级精确延时，并做 1ms 时基）。
