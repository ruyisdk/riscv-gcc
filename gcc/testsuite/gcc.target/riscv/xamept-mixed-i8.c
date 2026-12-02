/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

void
update (const unsigned char *a, const signed char *b, unsigned int *c, long ld)
{
  amept_m_u8_t x = __riscv_amept_load_u8 (a, ld);
  amept_m_i8_t y = __riscv_amept_load_t_i8 (b, ld);
  amept_acc_u32_t z = __riscv_amept_load_acc_u32 (c, ld);
  z = __riscv_amept_mmacc_u8_i8_u32 (z, x, y);
  __riscv_amept_store_u32 (c, z, ld);
}
/* { dg-final { scan-assembler {mmacc\s+acc[0-3]\.uint32,m[0-9]+\.uint8,m[0-9]+\.int8} } } */
/* { dg-final { scan-assembler {mla\.st\.e32} } } */
/* { dg-final { scan-assembler {msa\.st\.e32} } } */
