/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_zmmul_xamepte0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

#ifndef __RISCV_AMEPT_PARTIAL_U8_LOAD
#error missing unsigned byte partial loads
#endif

void
edge (const unsigned char *a, const unsigned char *b, unsigned *c, long ld,
      unsigned long m, unsigned long n, unsigned long k)
{
  amept_m_u8_t x = __riscv_amept_load_partial_u8 (a, ld, m, k);
  amept_m_u8_t y = __riscv_amept_load_t_partial_u8 (b, ld, n, k);
  amept_acc_u32_t z = __riscv_amept_load_partial_acc_u32 (c, ld, m, n);
  z = __riscv_amept_mmacc_u8_u32 (z, x, y);
  __riscv_amept_store_partial_u32 (c, z, ld, m, n);
}
/* { dg-final { scan-assembler-times {mls\.pst\.e8} 1 } } */
/* { dg-final { scan-assembler-times {mls\.ptst\.e8} 1 } } */
/* { dg-final { scan-assembler-times {mmacc\s+acc[0-9]+\.uint32,m[0-9]+\.uint8,m[0-9]+\.uint8} 1 } } */
/* { dg-final { scan-assembler-not {mls\.(st|tst)\.e8|mcvt} } } */
