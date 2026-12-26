/* { dg-do compile { target { riscv_p && { ! riscv_v } } } } */
/* { dg-options "-O3 -fvect-cost-model=unlimited -fdump-tree-vect-details" } */

unsigned int __attribute__ ((noipa))
ssd (const unsigned char *a, const unsigned char *b, int n, unsigned int acc)
{
  for (int i = 0; i < n; ++i)
    {
      int d = a[i] - b[i];
      acc += d * d;
    }
  return acc;
}

/* { dg-final { scan-tree-dump "byte_ssd pattern recognized" "vect" } } */
/* { dg-final { scan-assembler {pabdu\.d?b} } } */
/* { dg-final { scan-assembler {pm4addau\.b} } } */
