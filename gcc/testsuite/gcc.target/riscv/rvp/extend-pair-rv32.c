/* { dg-do assemble } */
/* { dg-options "-O3 -march=rv32imcp_zba_zbb -mabi=ilp32 -mtune=size -fwrapv -fno-split-wide-types" } */

/* WADD and WADDU cannot write an odd pair such as a1:a2 directly,
   even when it is the argument location required by the ABI.  */
extern int sink (int, long long);

#define CHECK_EXTEND(NAME, TYPE)                        \
  int                                                   \
  NAME (TYPE a, TYPE b, TYPE c, TYPE d, int y, int *p)  \
  {                                                     \
    if ((TYPE) y > a)                                   \
      p[0] = sink (y, a);                               \
    if ((TYPE) y > b)                                   \
      p[1] = sink (y, b);                               \
    if ((TYPE) y > c)                                   \
      p[2] = sink (y, c);                               \
    if ((TYPE) y > d)                                   \
      p[3] = sink (y, d);                               \
    p[4] = sink (y, a);                                 \
    p[5] = sink (y, b);                                 \
    p[6] = sink (y, c);                                 \
    p[7] = sink (y, d);                                 \
    return a + b + c + d + y;                           \
  }

CHECK_EXTEND (sign_ext, int)
CHECK_EXTEND (zero_ext, unsigned)
