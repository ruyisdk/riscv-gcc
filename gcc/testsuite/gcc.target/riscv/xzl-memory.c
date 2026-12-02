/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64imc_xzl0p1 -mabi=lp64" } */

long load (const long *p) { return p[8192]; }
void store (long *p, long x) { p[8192] = x; }
long signed_byte (const signed char *p) { return p[4096]; }
unsigned long unsigned_byte (const unsigned char *p) { return p[4096]; }

/* { dg-final { scan-assembler {l\.ld\s} } } */
/* { dg-final { scan-assembler {l\.sd\s} } } */
/* { dg-final { scan-assembler {l\.lb\s} } } */
/* { dg-final { scan-assembler {l\.lbu\s} } } */
