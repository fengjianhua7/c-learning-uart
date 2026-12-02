/* 6. 本课唯一任务：`reg_map_test.c`

在 PC 上验证「结构体偏移 = 寄存器偏移」和「位操作不伤无辜位」。
**代码自己写**，下面只给接口契约和验收标准。
gcc -std=c11 -Wall -Wextra -Werror -g reg_map_test.c -o reg_map_test.exe
### 契约

- 文件：`C:\Users\fengjianhua\Desktop\learning\lesson_01\reg_map_test.c`
- 依赖：仅 `<stdint.h>`、`<stdio.h>`、`<stddef.h>`
- 结构体名 `GPIO_TypeDef`，7 个成员，顺序与手册 9.1 节一致
- 打印格式：`Expected / Actual / PASS / FAIL`，末尾 `Summary : N/5 passed`
- 全部通过 `return 0`，否则 `return 1`
- 零警告通过严格参数编译

### 验收用例

| # | 检查项 | 输入 | 期望 |
|---|---|---|---|
| 1 | 6 个成员偏移依次为 | — | `0x00 0x04 0x08 0x0C 0x10 0x14 0x18` |
| 2 | `LCKR` 成员宽度 | — | `4`（用 `sizeof` 取，不是 `offsetof`） |
| 3 | 清零 bit[3:2]，其他位不变 | `0x44444444` | `0x44444440` |
| 4 | 再写入二进制 `10` 到 bit[3:2] | `0x44444440` | `0x44444448` |
| 5 | 取反 bit20 | `0x44444448` | `0x44544448` |

> 用例 2 是专门用来抓书上那个 `uint16_t` 错误的：写成 `uint16_t` 时用例 1、3、4、5 全过，
> 只有用例 2 会 FAIL。这就是「测试要覆盖到才会发现」的现实版本。

### 判定标准

- 代码正确 ≠ 编译通过 ≠ 用例全过。三者分别确认，分别记录。
- 故意把用例 5 的期望值改成 `0x44544449`，确认程序能报 FAIL 且 `exit code 1` —— 这是验证「测试本身有效」，
  沿用你上次验证 `check_command` 的做法。
- 完成后在 `LEARNING_PROGRESS.md` 追加记录。*/

#include <stdint.h>
#include <stdio.h>
#include <stddef.h>

typedef struct
{
    uint32_t CRL;  /* 偏移 0x00 */
    uint32_t CRH;  /* 偏移 0x04 */
    uint32_t IDR;  /* 偏移 0x08 */
    uint32_t ODR;  /* 偏移 0x0C */
    uint32_t BSRR; /* 偏移 0x10 */
    uint32_t BRR;  /* 偏移 0x14 */
    uint32_t LCKR; /* 偏移 0x18 */
} GPIO_TypeDef;

_Static_assert(offsetof(GPIO_TypeDef, CRL) == 0x00, "CRL offset must be 0x00");
_Static_assert(offsetof(GPIO_TypeDef, BRR) == 0x14, "BRR offset must be 0x14");
_Static_assert(offsetof(GPIO_TypeDef, LCKR) == 0x18, "LCKR offset must be 0x18");

static int g_total;
static int g_passed;

static void check_u32(const char *name, uint32_t expected, uint32_t actual)
{
    g_total++;
    if (expected == actual)
    {
        g_passed++;
        printf("%-30s Expected 0x%08X  Actual 0x%08X  PASS\n", name, expected, actual);
    }
    else
    {
        printf("%-30s Expected 0x%08X  Actual 0x%08X  FAIL\n", name, expected, actual);
    }
}

static void check_size(const char *name, size_t expected, size_t actual)
{
    g_total++;
    if (expected == actual)
    {
        g_passed++;
        printf("%-30s Expected %10zu  Actual %10zu  PASS\n", name, expected, actual);
    }
    else
    {
        printf("%-30s Expected %10zu  Actual %10zu  FAIL\n", name, expected, actual);
    }
}

/* ------------------------------------------------------------------
 * 3. 主程序
 * ------------------------------------------------------------------ */
int main(void)
{
    printf("=== reg_map_test : GPIO_TypeDef layout ===\n");

    /* 用例 1：逐成员验证偏移 */
    check_u32("offsetof CRL", 0x00u, (uint32_t)offsetof(GPIO_TypeDef, CRL));
    check_u32("offsetof CRH", 0x04u, (uint32_t)offsetof(GPIO_TypeDef, CRH));
    check_u32("offsetof IDR", 0x08u, (uint32_t)offsetof(GPIO_TypeDef, IDR));
    check_u32("offsetof ODR", 0x0Cu, (uint32_t)offsetof(GPIO_TypeDef, ODR));
    check_u32("offsetof BSRR", 0x10u, (uint32_t)offsetof(GPIO_TypeDef, BSRR));
    check_u32("offsetof BRR", 0x14u, (uint32_t)offsetof(GPIO_TypeDef, BRR));
    check_u32("offsetof LCKR", 0x18u, (uint32_t)offsetof(GPIO_TypeDef, LCKR));

    /* 用例 2：整体大小。7 个 uint32_t = 28 字节 = 0x1C */
    check_size("sizeof GPIO_TypeDef", 0x1Cu, sizeof(GPIO_TypeDef));

    check_size("sizeof LCKR", 4, sizeof(((GPIO_TypeDef *)0)->LCKR));

    const uint32_t bits_mask = 0x3u; /* 占 2 位 */
    const unsigned bits_pos = 2u;    /* 从 bit2 开始 */

    uint32_t crl = 0x44444444u;

    crl &= ~(bits_mask << bits_pos); /* 清零 bit[3:2]，其他位不变 */
    check_u32("clear bit[3:2]", 0x44444440u, crl);

    crl |= (0x2u << bits_pos); /* 往 bit[3:2] 写入 0b10 */
    check_u32("set bit[3:2]", 0x44444448u, crl);

    crl ^= (0x1u << 20); /*  bit20 取反*/
    check_u32("toggle bit20", 0x44544448u, crl);   


    printf("\nSummary : %d/%d passed\n", g_passed, g_total);

    return (g_passed == g_total) ? 0 : 1;
}
