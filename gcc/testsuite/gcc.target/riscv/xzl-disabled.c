/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64imc -mabi=lp64" } */
/* { dg-final { scan-assembler-not "\\tl\\." } } */

unsigned long constant46 (void) { return 0x123456789abUL; }
unsigned long add (unsigned long x) { return x + 1234567; }
