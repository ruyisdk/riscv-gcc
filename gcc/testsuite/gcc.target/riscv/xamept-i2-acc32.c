/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#ifndef __RISCV_AMEPT_TYPED_I2_I32
#error missing packed integer capability
#endif

void
update (const unsigned char *a, const unsigned char *b, unsigned int *c,
	long lda, long ldb, long ldc)
{
  amept_m_i2_t x = __riscv_amept_load_i2 (a, lda);
  amept_m_u2_t y = __riscv_amept_load_t_u2 (b, ldb);
  amept_acc_u32_t z = __riscv_amept_load_acc_u32 (c, ldc);
  z = __riscv_amept_mmacc_i2_u2_u32 (z, x, y);
  __riscv_amept_store_u32 (c, z, ldc);
}
/* { dg-final { scan-assembler {mls\.st\.e2} } } */
/* { dg-final { scan-assembler {mls\.tst\.e2} } } */
/* { dg-final { scan-assembler {mmacc\s+acc[0-3]\.uint32,m[0-9]+\.int2,m[0-9]+\.uint2} } } */
