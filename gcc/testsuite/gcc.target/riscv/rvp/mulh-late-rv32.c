/* { dg-do compile } */
/* { dg-options "-O3 -march=rv32imcp0p6_zba_zbb -mabi=ilp32 -mtune=size -flate-combine-instructions" } */

/* A non-16 shift cannot absorb the temporary signed widening multiply.
   Late combine must leave an insn that can still be emitted.  */
int
mul_shift_15 (int x, int y)
{
  return (long long) x * (short) y >> 15;
}

int
mul_shift_17 (int x, int y)
{
  return (long long) x * (short) y >> 17;
}
