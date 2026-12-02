/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#if !defined (__RISCV_AMEPT_TYPED_I4_I32) || defined (__RISCV_AMEPT_TYPED_BLOCK_SCALE)
#error incorrect base packed integer capabilities
#endif

void
update (const unsigned char *a, const unsigned char *b, int *c,
	long lda, long ldb, long ldc)
{
  amept_m_u4_t x = __riscv_amept_load_u4 (a, lda);
  amept_m_i4_t y = __riscv_amept_load_t_i4 (b, ldb);
  amept_acc_i32_t z = __riscv_amept_load_acc_i32 (c, ldc);
  z = __riscv_amept_mmacc_u4_i4_i32 (z, x, y);
  __riscv_amept_store_i32 (c, z, ldc);
}
/* { dg-final { scan-assembler {mls\.st\.e4} } } */
/* { dg-final { scan-assembler {mls\.tst\.e4} } } */
/* { dg-final { scan-assembler {mmacc\s+acc[0-3]\.int32,m[0-9]+\.uint4,m[0-9]+\.int4} } } */
