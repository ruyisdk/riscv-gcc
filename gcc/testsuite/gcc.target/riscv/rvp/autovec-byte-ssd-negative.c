/* { dg-do compile { target { riscv_p && { ! riscv_v } } } } */
/* { dg-options "-O3 -fvect-cost-model=unlimited -fdump-tree-vect-details" } */

typedef unsigned char u8;

unsigned int
not_square (const u8 *a, const u8 *b, int n)
{
  unsigned int acc = 0;
  for (int i = 0; i < n; ++i)
    {
      int d = a[i] - b[i];
      acc += d * (d - 1);
    }
  return acc;
}

unsigned int
mixed_sign (const u8 *a, const signed char *b, int n)
{
  unsigned int acc = 0;
  for (int i = 0; i < n; ++i)
    {
      int d = a[i] - b[i];
      acc += d * d;
    }
  return acc;
}

unsigned int
truncated (const u8 *a, const u8 *b, int n)
{
  unsigned int acc = 0;
  for (int i = 0; i < n; ++i)
    {
      signed char d = a[i] - b[i];
      acc += d * d;
    }
  return acc;
}

/* Avoid exposing fixed-size reductions to complete unrolling.  */
unsigned int
fixed_size (const u8 *a, const u8 *b)
{
  unsigned int acc = 0;
  for (int i = 0; i < 16; ++i)
    {
      int d = a[i] - b[i];
      acc += d * d;
    }
  return acc;
}

/* { dg-final { scan-tree-dump-not "byte_ssd pattern recognized" "vect" } } */
