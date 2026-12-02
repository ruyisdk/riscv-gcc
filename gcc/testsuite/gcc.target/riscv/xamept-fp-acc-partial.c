/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#ifndef __RISCV_AMEPT_PARTIAL_ACC_F32_MEMORY
#error missing partial FP32 accumulator memory support
#endif

void
copy (const void *src, void *dst, long ld, unsigned long rows, unsigned long cols)
{
  amept_acc_f32_t z = __riscv_amept_load_partial_acc_f32 (src, ld, rows, cols);
  __riscv_amept_store_partial_f32 (dst, z, ld, rows, cols);
}
/* { dg-final { scan-assembler-times {mla\.pst\.e32} 1 } } */
/* { dg-final { scan-assembler-times {msa\.pst\.e32} 1 } } */
/* { dg-final { scan-assembler-not {mla\.st\.e32|mzero} } } */
