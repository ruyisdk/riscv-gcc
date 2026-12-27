#include <riscv_ame_pt.h>

void
broadcast (const void *p, void *q, long ld)
{
  amept_m_i8_t x = __riscv_amept_load_i8 (p, 0);
  __riscv_amept_store_i8 (q, x, ld);
}

void
full (const void *p, void *q, long ld)
{
  amept_m_i16_t x = __riscv_amept_load_t_partial_i16 (p, 0, 0, 0);
  __riscv_amept_store_partial_i16 (q, x, ld, 0, 0);
}

void
edge (const void *p, void *q, long ld)
{
  amept_m_i16_t x = __riscv_amept_load_partial_i16 (p, 8, 0, 1);
  __riscv_amept_store_t_partial_i16 (q, x, 8, 1, 0);
}

void
raw (void *p, void *q)
{
  __riscv_amept_raw_load_i8 (0, p, 0);
  __riscv_amept_raw_load_t_i8 (1, p, 0);
  __riscv_amept_raw_store_i32 (0, q, 0);
  __riscv_amept_raw_memory (8, 2, AMEPT_E8, 0, p, 0);
}
