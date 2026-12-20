/* { dg-do assemble } */
/* { dg-options "-O3 -march=rv32imcp_zba_zbb -mabi=ilp32 -mtune=size -fwrapv" } */

/* The fourth named argument starts in a3.  The ABI permits a split
   across a3 and a4, but PSLLI.DH needs an even destination.  */
typedef unsigned short v4hu __attribute__ ((vector_size (8)));
extern int sink (int, int, int, v4hu);

v4hu
shift_args (v4hu a, v4hu b, int y, int *out)
{
  if (y & 1)
    out[0] = sink (y, y + 1, y + 2, a << 1);
  if (y & 2)
    out[1] = sink (y, y + 1, y + 2, a << 2);
  if (y & 4)
    out[2] = sink (y, y + 1, y + 2, a << 3);
  if (y & 8)
    out[3] = sink (y, y + 1, y + 2, a << 4);
  out[4] = sink (y, y + 1, y + 2, a << 1);
  out[5] = sink (y, y + 1, y + 2, a << 2);
  out[6] = sink (y, y + 1, y + 2, a << 3);
  out[7] = sink (y, y + 1, y + 2, a << 4);
  return a + b;
}
