/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#if defined (__RISCV_AMEPT_TYPED_I8) || defined (__RISCV_AMEPT_PARTIAL_I8) \
    || defined (__RISCV_AMEPT_INTEGER_OPS) || defined (__RISCV_AMEPT_TYPED_MIXED_I8) \
    || defined (__RISCV_AMEPT_TYPED_I16_I32) || defined (__RISCV_AMEPT_TYPED_I4_I32) \
    || defined (__RISCV_AMEPT_TYPED_I2_I32) || !defined (__RISCV_AMEPT_RAW_I8)
#error incorrect AMEPT capabilities without M or Zmmul
#endif

void raw (void) { __riscv_amept_raw_zero (0); }
/* { dg-final { scan-assembler {mzero\s+acc0} } } */
