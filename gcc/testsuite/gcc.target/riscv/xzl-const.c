/* { dg-do assemble } */
/* { dg-options "-O2 -march=rv64imc_xzl0p1 -mabi=lp64" } */

unsigned long constant32 (void) { return 0x12345678UL; }
unsigned long unsigned32 (void) { return 0x9abcdef0UL; }
unsigned long constant46 (void) { return 0x123456789abUL; }
unsigned long constant64 (void) { return 0x123456789abcdef0UL; }
unsigned long add (unsigned long x) { return x + 1234567; }
unsigned long mask (unsigned long x) { return x & 1234567; }
unsigned long combine (unsigned long x) { return x | 1234567; }
unsigned long toggle (unsigned long x) { return x ^ 1234567; }
