/* { dg-do run { target riscv_p } } */
/* { dg-options "-O2" } */

#include <riscv_packed_simd.h>

/* The suffix describes the result: the same halfwords can produce two
   separate 32-bit sums or a single 64-bit sum.  */
static volatile int16x4_t a = { -32768, -32768, -32768, -32768 };
static volatile int16x4_t b = { -32768, -32768, 32767, 32767 };
static volatile int32x2_t w = { 100000, -200000 };

int
main (void)
{
  int16x4_t x = a, y = b;
  uint16x4_t abs = __riscv_pabs_u16x4 (x);
  uint16x4_t diff = __riscv_pabd_u16x4 (x, y);
  int32x2_t pair = __riscv_pm2add_i32x2 (x, y);
  int64_t sum = __riscv_pm4adda_i64 (INT64_C (1) << 34, x, y);
  int32x2_t z = w;
  int64_t dot = __riscv_pm2add_i64 (z, z);

  for (int i = 0; i < 4; ++i)
    if (abs[i] != 32768 || diff[i] != (i < 2 ? 0 : 65535))
      __builtin_abort ();
  if (pair[0] != INT32_MIN || pair[1] != -2147418112
      || sum != (INT64_C (1) << 34) + 65536
      || dot != INT64_C (50000000000))
    __builtin_abort ();
  return 0;
}
