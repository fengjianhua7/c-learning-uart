/* reg_map_demo.c — 示例：寄存器映射 + 位操作的 PC 验证骨架
 *
 * 这不是你的作业。你的作业是 reg_map_test.c：GPIO_TypeDef + 5 条用例。
 * 本文件演示三件事：
 *   1. 结构体成员偏移怎么验证（offsetof）
 *   2. 保留位（Reserved）为什么必须占位 —— 用 FLASH_TypeDef 的真布局演示
 *   3. 位操作怎么写成可验收的用例
 *
 * 编译：gcc -std=c11 -Wall -Wextra -Werror -g reg_map_demo.c -o reg_map_demo.exe
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ------------------------------------------------------------------
 * 1. 寄存器结构体
 *
 * FLASH 外设寄存器布局（参考手册 3.3.3 节，Flash 接口寄存器）：
 *   0x00 ACR      访问控制
 *   0x04 KEYR     密钥
 *   0x08 OPTKEYR  选项字节密钥
 *   0x0C SR       状态
 *   0x10 CR       控制
 *   0x14 AR       地址
 *   0x18 Reserved <-- 空洞
 *   0x1C OBR      选项字节
 *   0x20 WRPR     写保护
 *
 * 注意 0x18 那个空洞：手册里写 Reserved，结构体里也必须写一个 uint32_t 占位。
 * 少写这一行，OBR 会跑到 0x18、WRPR 跑到 0x1C —— 编译器一句话都不会说。
 * ------------------------------------------------------------------ */
typedef struct {
    uint32_t ACR;        /* 0x00 */
    uint32_t KEYR;       /* 0x04 */
    uint32_t OPTKEYR;    /* 0x08 */
    uint32_t SR;         /* 0x0C */
    uint32_t CR;         /* 0x10 */
    uint32_t AR;         /* 0x14 */
    uint32_t RESERVED0;  /* 0x18 占位，不对应任何寄存器 */
    uint32_t OBR;        /* 0x1C */
    uint32_t WRPR;       /* 0x20 */
} FLASH_TypeDef;

/* 编译期断言：偏移错了直接编译失败，比运行到用例才发现更早。
 * 这是 C11 的 _Static_assert，你的作业里也可以用。 */
_Static_assert(offsetof(FLASH_TypeDef, ACR)  == 0x00, "ACR offset must be 0x00");
_Static_assert(offsetof(FLASH_TypeDef, OBR)  == 0x1C, "OBR offset must be 0x1C");
_Static_assert(offsetof(FLASH_TypeDef, WRPR) == 0x20, "WRPR offset must be 0x20");

/* ------------------------------------------------------------------
 * 2. 测试框架：和你上次写 check_command 那套一样
 * ------------------------------------------------------------------ */
static int g_total;
static int g_passed;

static void check_u32(const char *name, uint32_t expected, uint32_t actual)
{
    g_total++;
    if (expected == actual) {
        g_passed++;
        printf("%-30s Expected 0x%08X  Actual 0x%08X  PASS\n", name, expected, actual);
    } else {
        printf("%-30s Expected 0x%08X  Actual 0x%08X  FAIL\n", name, expected, actual);
    }
}

static void check_size(const char *name, size_t expected, size_t actual)
{
    g_total++;
    if (expected == actual) {
        g_passed++;
        printf("%-30s Expected %10zu  Actual %10zu  PASS\n", name, expected, actual);
    } else {
        printf("%-30s Expected %10zu  Actual %10zu  FAIL\n", name, expected, actual);
    }
}

/* ------------------------------------------------------------------
 * 3. 主程序
 * ------------------------------------------------------------------ */
int main(void)
{
    printf("=== reg_map_demo : FLASH_TypeDef layout ===\n");

    /* 用例 1：逐成员验证偏移 */
    check_u32("offsetof ACR",    0x00u, (uint32_t)offsetof(FLASH_TypeDef, ACR));
    check_u32("offsetof KEYR",   0x04u, (uint32_t)offsetof(FLASH_TypeDef, KEYR));
    check_u32("offsetof OPTKEYR",0x08u, (uint32_t)offsetof(FLASH_TypeDef, OPTKEYR));
    check_u32("offsetof SR",     0x0Cu, (uint32_t)offsetof(FLASH_TypeDef, SR));
    check_u32("offsetof CR",     0x10u, (uint32_t)offsetof(FLASH_TypeDef, CR));
    check_u32("offsetof AR",     0x14u, (uint32_t)offsetof(FLASH_TypeDef, AR));
    check_u32("offsetof OBR",    0x1Cu, (uint32_t)offsetof(FLASH_TypeDef, OBR));
    check_u32("offsetof WRPR",   0x20u, (uint32_t)offsetof(FLASH_TypeDef, WRPR));

    /* 用例 2：整体大小。9 个 uint32_t = 36 字节 = 0x24 */
    check_size("sizeof FLASH_TypeDef", 0x24u, sizeof(FLASH_TypeDef));

    /* 用例 3、4：位操作 —— 把 ACR 的 LATENCY(bit[2:0]) 从 0b010 改成 0b001
     *
     * 真实场景：第 7、8 章配 72 MHz 时要把 FLASH 等待周期从 0 改成 2，
     * 就是改这个字段。掩码和位置都必须自己给，不许写字面量。 */
    const uint32_t latency_mask = 0x7u;  /* 该字段占 3 位 */
    const unsigned latency_pos  = 0u;    /* 从 bit0 开始 */
    const uint32_t new_latency  = 1u;    /* 目标值 0b001 */

    uint32_t acr     = 0x00000032u;                       /* 假设原值 */
    uint32_t cleared = acr & ~(latency_mask << latency_pos);  /* 先清零 */
    uint32_t written = cleared | (new_latency << latency_pos); /* 再写入 */

    
    check_u32("ACR clear bit[2:0]",   0x00000030u, cleared);
    check_u32("ACR latency = 001",    0x00000031u, written);

    printf("\nSummary : %d/%d passed\n", g_passed, g_total);

    return (g_passed == g_total) ? 0 : 1;
}
