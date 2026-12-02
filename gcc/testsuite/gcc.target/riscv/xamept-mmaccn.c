/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32im_xameptn0p4 -mabi=ilp32" } */
#include <riscv_ame_pt.h>

void
normal_tile (void *a, void *b, void *c, long ld)
{
  amept_m_f16_t x = __riscv_amept_load_f16 (a, ld);
  amept_m_bf16_t y = __riscv_amept_load_bf16 (b, ld);
  amept_acc_f32_t z = __riscv_amept_zero_f32 ();
  z = __riscv_amept_mmaccn_f16_bf16_f32 (z, x, y);
  __riscv_amept_store_f32 (c, z, ld);
}
/* { dg-final { scan-assembler {mmaccn\s+acc[0-7]\.fp32,m[0-9]+\.fp16,m[0-9]+\.bf16} } } */
