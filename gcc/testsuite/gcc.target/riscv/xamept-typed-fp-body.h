#include <riscv_ame_pt.h>

void
bf16_tile (const void *a, const void *b, float *c, long ld)
{
  amept_m_bf16_t x = __riscv_amept_load_bf16 (a, ld);
  amept_m_bf16_t y = __riscv_amept_load_t_bf16 (b, ld);
  amept_acc_f32_t acc = __riscv_amept_zero_f32 ();
  __riscv_amept_store_f32 (c, __riscv_amept_mmacc_bf16_f32 (acc, x, y), ld);
}

void
f32_tile (const float *a, const float *b, float *c, long ld)
{
  amept_m_f32x2_t x = __riscv_amept_load_f32x2 (a, ld);
  amept_m_f32x2_t y = __riscv_amept_load_t_f32x2 (b, ld);
  amept_acc_f32_t acc = __riscv_amept_zero_f32 ();
  __riscv_amept_store_f32 (c, __riscv_amept_mmacc_f32x2_f32 (acc, x, y), ld);
}
