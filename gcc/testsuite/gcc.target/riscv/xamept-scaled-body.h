#include <riscv_ame_pt.h>

void
scaled_tile (const void *a, const void *b, const void *sa, const void *sb,
	     float *out, long ld)
{
  amept_m_e4m3_t x = __riscv_amept_load_e4m3 (a, ld);
  amept_m_e5m2_t y = __riscv_amept_load_t_e5m2 (b, ld);
  amept_m_e8m0_t u = __riscv_amept_load_e8m0 (sa, ld);
  amept_m_e8m0_t v = __riscv_amept_load_e8m0 (sb, ld);
  amept_acc_f32_t acc = __riscv_amept_zero_f32 ();
  acc = __riscv_amept_mmaccs_e4m3_e5m2_f32 (acc, x, y, u, v, 0, 1);
  acc = __riscv_amept_mmaccs_b16_e5m2_e4m3_f32 (acc, y, x, v, u, 2, 3);
  __riscv_amept_store_f32 (out, acc, ld);
}
