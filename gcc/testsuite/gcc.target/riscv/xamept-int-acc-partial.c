/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#ifndef __RISCV_AMEPT_PARTIAL_ACC_I32_U32_MEMORY
#error missing integer partial accumulator memory
#endif

#define COPY(T) \
  void copy_##T (const void *p, void *q, long ld, unsigned long r, unsigned long c) \
  { \
    amept_acc_##T##_t acc = __riscv_amept_load_partial_acc_##T (p, ld, r, c); \
    __riscv_amept_store_partial_##T (q, acc, ld, r, c); \
  }
COPY (i32)
COPY (u32)
/* { dg-final { scan-assembler-times {mla\.pst\.e32} 2 } } */
/* { dg-final { scan-assembler-times {msa\.pst\.e32} 2 } } */
/* { dg-final { scan-assembler-not {m[ls]a\.st\.e32|mzero|mcvt} } } */
