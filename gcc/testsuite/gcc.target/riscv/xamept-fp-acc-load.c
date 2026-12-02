/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64if_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#ifndef __RISCV_AMEPT_TYPED_ACC_F32_MEMORY
#error missing FP32 accumulator memory support
#endif

void
update (const void *a, const void *b, float *c, long lda, long ldb, long ldc)
{
  amept_acc_f32_t z = __riscv_amept_load_acc_f32 (c, ldc);
  amept_m_bf16_t x = __riscv_amept_load_bf16 (a, lda);
  amept_m_bf16_t y = __riscv_amept_load_t_bf16 (b, ldb);
  z = __riscv_amept_mmacc_bf16_f32 (z, x, y);
  __riscv_amept_store_f32 (c, z, ldc);
}
/* { dg-final { scan-assembler-times {mla\.st\.e32} 1 } } */
/* { dg-final { scan-assembler-times {mmacc\s+acc[0-3]\.fp32} 1 } } */
/* { dg-final { scan-assembler-times {msa\.st\.e32} 1 } } */
/* { dg-final { scan-assembler-not {mzero} } } */
