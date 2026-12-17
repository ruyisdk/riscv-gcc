#include <riscv_ame_pt.h>

void
postop (void *p, void *q, long ld)
{
  amept_acc_f32_t x = __riscv_amept_load_acc_f32 (p, ld);
  amept_m_i4_t y = __riscv_amept_load_i4 (q, ld);
  y = __riscv_amept_cvt_part_f32_i4 (y, x, 3, 0);
  __riscv_amept_store_i4 (q, y, ld);
  x = __riscv_amept_cvt_part_i4_f32 (x, y, 0, 3);
  x = __riscv_amept_redmax_row_f32 (__riscv_amept_zero_f32 (), x);
  amept_m_f32x2_t a = __riscv_amept_cvt_f32_f32x2 (x);
  amept_m_f32x2_t b = __riscv_amept_exp2_f32x2 (a);
  __riscv_amept_store_f32x2 (p, __riscv_amept_fma_f32x2 (b, a, b), ld);
}
