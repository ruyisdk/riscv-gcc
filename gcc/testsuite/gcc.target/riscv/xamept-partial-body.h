#include <riscv_ame_pt.h>

void
partial_tile (const void *a, const void *b, void *c, long ld,
	      unsigned long rows, unsigned long columns, unsigned long inner)
{
  __riscv_amept_raw_fence ();
  amept_m_i8_t lhs = __riscv_amept_load_partial_i8 (a, ld, rows, inner);
  amept_m_i8_t rhs = __riscv_amept_load_t_partial_i8 (b, ld, columns, inner);
  amept_acc_i32_t sum = __riscv_amept_zero_i32 ();
  sum = __riscv_amept_mmacc_i8_i32 (sum, lhs, rhs);
  __riscv_amept_store_partial_i32 (c, sum, ld, rows, columns);
  __riscv_amept_raw_fence ();
}

extern void helper (void);

void
partial_call (const void *a, void *c, unsigned long count)
{
  amept_m_i8_t value = __riscv_amept_load_partial_i8 (a, 0, 1, count);
  amept_acc_i32_t sum = __riscv_amept_zero_i32 ();
  helper ();
  sum = __riscv_amept_mmacc_i8_i32 (sum, value, value);
  __riscv_amept_store_partial_i32 (c, sum, 1, 1, 1);
}

void
partial_counts (const void *a, void *c)
{
  amept_m_i8_t lhs = __riscv_amept_load_partial_i8 (a, 1, 0, ~0UL);
  amept_m_i8_t rhs = __riscv_amept_load_t_partial_i8 (a, 1, ~0UL, 0);
  amept_acc_i32_t sum = __riscv_amept_zero_i32 ();
  sum = __riscv_amept_mmacc_i8_i32 (sum, lhs, rhs);
  __riscv_amept_store_partial_i32 (c, sum, 1, 0, ~0UL);
}
