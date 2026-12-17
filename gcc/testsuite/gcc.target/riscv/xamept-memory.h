#include <riscv_ame_pt.h>

void
tiles (const void *src, void *dst)
{
  amept_m_i4_t a = __riscv_amept_load_t_partial_i4 (src, 16, 3, 5);
  __riscv_amept_store_t_partial_i4 (dst, a, 16, 3, 5);
  amept_m_e2m3_t b = __riscv_amept_load_partial_p6_e2m3 (src, 16, 0, 7);
  __riscv_amept_store_p6_e2m3 (dst, b, 16);
  amept_acc_f32_t c = __riscv_amept_load_t_partial_acc_f32 (src, 8, 2, 0);
  __riscv_amept_store_t_f32 (dst, c, 8);
  amept_m_tf32x2_t d = __riscv_amept_load_partial_tf32x2 (src, 8, 0, 0);
  __riscv_amept_store_t_tf32x2 (dst, d, 8);
}
