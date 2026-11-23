/* { dg-do run { target riscv_p } } */
/* { dg-options "-O2" } */

#include <riscv_packed_simd.h>

/* Exercise constant and register counts with the same input lanes.  */
static volatile uint8x4_t bytes = { 0, 1, 0x81, 0xff };
static volatile uint16x4_t halves = { 0x8000, 0x7fff, 0xffff, 1 };

static inline __attribute__ ((always_inline)) void
check (unsigned count)
{
  uint8x4_t b = bytes;
  uint16x4_t h = halves;
  unsigned n = count & 31;
  uint8x4_t left = __riscv_psll_s_u8x4 (b, count);
  uint8x4_t right = __riscv_psrl_s_u8x4 (b, count);
  int8x4_t aright = __riscv_psra_s_i8x4 ((int8x4_t) b, count);
  uint16x4_t wide = __riscv_pwsll_s_u16x4 (b, count);
  int16x4_t swide = __riscv_pwsla_s_i16x4 ((int8x4_t) b, count);
  uint8x4_t narrow = __riscv_pnsrl_s_u8x4 (h, count);
  int8x4_t snarrow = __riscv_pnsra_s_i8x4 ((int16x4_t) h, count);
  int8x4_t rounded = __riscv_pnsrar_s_i8x4 ((int16x4_t) h, count);
  uint8x4_t clip = __riscv_pnclipru_s_u8x4 (h, count);

  for (int i = 0; i < 4; ++i)
    {
      unsigned u = h[i], bias = n ? 1u << (n - 1) : 0;
      int s = (int16_t) u, sb = (int8_t) b[i];
      unsigned r = (u + bias) >> n;
      if (left[i] != (uint8_t) ((unsigned) b[i] << n)
	  || right[i] != (b[i] >> n)
	  || aright[i] != (sb >> n)
	  || wide[i] != (uint16_t) ((unsigned) b[i] << n)
	  || (uint16_t) swide[i] != (uint16_t) ((unsigned) sb << n)
	  || narrow[i] != (uint8_t) (u >> n)
	  || snarrow[i] != (int8_t) (s >> n)
	  || rounded[i] != (int8_t) ((s + (int) bias) >> n)
	  || clip[i] != (r > 255 ? 255 : r))
	__builtin_abort ();
    }
}

static void __attribute__ ((noipa))
variable (unsigned n)
{
  check (n);
}

int
main (void)
{
  for (unsigned i = 0; i < 64; ++i)
    variable (i);
  check (8);
  check (16);
  check (17);
  check (31);
  check (32);
  check (~0u);
  return 0;
}
