/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64if_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#if !defined (__RISCV_AMEPT_TYPED_FP4_FP8_F32) || defined (__RISCV_AMEPT_TYPED_BLOCK_SCALE)
#error incorrect ordinary floating multiply capabilities
#endif

void
update (const void *a, const void *b, float *dst, long ld)
{
  amept_m_e2m1_t x = __riscv_amept_load_e2m1 (a, ld);
  amept_m_e2m1_t y = __riscv_amept_load_t_e2m1 (b, ld);
  amept_acc_f32_t z = __riscv_amept_mmacc_e2m1_f32 (__riscv_amept_zero_f32 (), x, y);
  amept_m_e5m2_t u = __riscv_amept_load_e5m2 (a, ld);
  amept_m_e4m3_t v = __riscv_amept_load_t_e4m3 (b, ld);
  z = __riscv_amept_mmacc_e5m2_e4m3_f32 (z, u, v);
  __riscv_amept_store_f32 (dst, z, ld);
}
/* { dg-final { scan-assembler-times {mmacc\s+acc[0-3]\.fp32,} 2 } } */
/* { dg-final { scan-assembler-not {mmaccs|mmaccn} } } */
