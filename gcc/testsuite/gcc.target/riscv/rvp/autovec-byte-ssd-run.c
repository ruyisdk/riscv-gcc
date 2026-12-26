/* { dg-do run { target riscv_p } } */
/* { dg-options "-O3" } */

#include "autovec-byte-ssd.c"

static unsigned char a[65537] __attribute__ ((aligned (8)));
static unsigned char b[65537] __attribute__ ((aligned (8)));

static void __attribute__ ((noipa, optimize ("O1", "no-tree-vectorize")))
check (const unsigned char *x, const unsigned char *y, int n)
{
  unsigned int expected = -29U;
  for (int i = 0; i < n; ++i)
    {
      int d = (int) x[i] - (int) y[i];
      expected += d * d;
    }
  if (ssd (x, y, n, -29U) != expected)
    __builtin_abort ();
}

int
main (void)
{
  for (int i = 0; i <= 65536; ++i)
    {
      a[i] = i >> 8;
      b[i] = i;
    }
  for (int n = 0; n < 33; ++n)
    {
      check (a, b, n);
      check (b + 1, a, n);
    }
  check (a, b, 65536);
  check (b + 1, a, 65535);
  return 0;
}
