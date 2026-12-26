/* { dg-do run { target { rv64 && riscv_p } } } */
/* { dg-options "-O3" } */

/* The zero extension is visible in the top lanes.  Even if only the
   bottom word is used, a shift must not cross a halfword boundary.  */
typedef unsigned long long u64;
typedef unsigned short u16x4 __attribute__ ((vector_size (8)));

__attribute__ ((noipa)) u64
all_lanes (unsigned int x)
{
  return (u64) ((u16x4) (u64) x >> 8);
}

__attribute__ ((noipa)) u64
low_word (unsigned int x)
{
  return (u64) ((u16x4) (u64) x >> 8) & 0xffffffffu;
}

int
main (void)
{
  if (all_lanes (0x80000000u) != 0x00800000u
      || low_word (0x10000u) != 0
      || low_word (0x89abcdefu) != 0x008900cdu)
    __builtin_abort ();
  return 0;
}
