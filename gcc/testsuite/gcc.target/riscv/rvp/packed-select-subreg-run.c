/* { dg-do run { target { rv32 && riscv_p } } } */
/* { dg-options "-O3 -mtune=size -mstrict-align" } */

/* Combining a halfword load with a packed shuffle must not build a
   VEC_SELECT whose first operand is a scalar.  */
struct pixel { unsigned short red, green, blue, alpha; };

__attribute__ ((noipa)) void
extract (unsigned char *out, const struct pixel *in, int n)
{
  for (int i = 0; i < n; ++i)
    out[i] = in[i].red / 257U;
}

static struct pixel src[67] __attribute__ ((aligned (8)));
static unsigned char dst[67] __attribute__ ((aligned (8)));

int
main (void)
{
  for (int i = 0; i < 67; ++i)
    {
      src[i].red = (i * 37 % 256) * 257;
      src[i].green = 1;
    }
  extract (dst, src, 67);
  for (int i = 0; i < 67; ++i)
    if (dst[i] != i * 37 % 256)
      __builtin_abort ();
  return 0;
}
