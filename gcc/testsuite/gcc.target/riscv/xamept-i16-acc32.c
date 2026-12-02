/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32i_zmmul_xamepte0p4 -mabi=ilp32" } */
#include <riscv_ame_pt.h>

#if !defined (__RISCV_AMEPT_TYPED_I16_I32) || defined (__RISCV_AMEPT_TYPED_ACC64)
#error incorrect AMEPT capabilities for base halfword products
#endif

void
update (const unsigned short *a, const short *b, int *c, long ld)
{
  amept_m_u16_t x = __riscv_amept_load_u16 (a, ld);
  amept_m_i16_t y = __riscv_amept_load_t_i16 (b, ld);
  amept_acc_i32_t z = __riscv_amept_load_acc_i32 (c, ld);
  z = __riscv_amept_mmacc_u16_i16_i32 (z, x, y);
  __riscv_amept_store_i32 (c, z, ld);
}
/* { dg-final { scan-assembler {mmacc\s+acc[0-3]\.int32,m[0-9]+\.uint16,m[0-9]+\.int16} } } */
/* { dg-final { scan-assembler {mls\.tst\.e16} } } */
