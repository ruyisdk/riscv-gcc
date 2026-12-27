#include <riscv_ame_pt.h>

void
same_m (void *p, void *q, unsigned long r)
{
  amept_m_i16_t x = __riscv_amept_load_partial_i16 (p, 32, r, r);
  __riscv_amept_store_i16 (q, x, 32);
}

void
same_acc (void *p, void *q, unsigned long r)
{
  amept_acc_i32_t x = __riscv_amept_load_partial_acc_i32 (p, 32, r, r);
  __riscv_amept_store_i32 (q, x, 32);
}

void
group (void *p, void *q, unsigned long r, unsigned long c)
{
  amept_m_f32x2_t x = __riscv_amept_load_t_partial_f32x2 (p, 32, r, c);
  __riscv_amept_store_f32x2 (q, x, 32);
}

void
distinct (void *p, void *q, unsigned long r, unsigned long c)
{
  amept_m_bf16_t x = __riscv_amept_load_partial_bf16 (p, 32, r, c);
  __riscv_amept_store_bf16 (q, x, 32);
}

/* The same count clips differently on an N by 2N tile.  */
void
rectangular (void *p, void *q, unsigned long r)
{
  amept_m_i8_t x = __riscv_amept_load_partial_i8 (p, 32, r, r);
  __riscv_amept_store_i8 (q, x, 32);
}

void
whole (void *p, void *q, long ld)
{
  amept_m_i16_t x = __riscv_amept_load_t_partial_i16 (p, ld, ~0UL, ~0UL);
  __riscv_amept_store_i16 (q, x, 32);
}
