/* { dg-do compile { target riscv_p } } */
/* { dg-options "-O2 -fdump-tree-optimized" } */
/* { dg-final { scan-assembler-times {\tpabdsumu\.b\t} 4 } } */

/* { dg-final { scan-tree-dump-times {__builtin_riscv_pabdsumu_u8x4_u32} 4 "optimized" } } */

#include <riscv_packed_simd.h>

#define sad __riscv_pabdsumu_u8x4_u32

void
sad_unused (uint8x4_t a, uint8x4_t b)
{
  sad (a, b);
}

uint32_t
sad_twice (uint8x4_t a, uint8x4_t b)
{
  return sad (a, b) + sad (a, b);
}

uint32_t
sad_store (uint8x4_t a, uint8x4_t b, uint32_t *out)
{
  uint32_t s = sad (a, b);
  *out = s;
  return s + sad (a, b);
}

uint32_t
sad_reload (uint8x4_t *in, uint8x4_t *out, uint8x4_t x, uint8x4_t y)
{
  uint32_t s = sad (*in, x);
  *out = y;
  return s + sad (*in, x);
}
