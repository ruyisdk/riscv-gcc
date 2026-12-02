/* { dg-do assemble } */
/* { dg-options "-O2 -march=rv32imc_xzl0p1 -mabi=ilp32" } */

unsigned long constant32 (void) { return 0x12345678UL; }
unsigned long unsigned32 (void) { return 0x9abcdef0UL; }
unsigned long add (unsigned long x) { return x + 1234567; }
unsigned long mask (unsigned long x) { return x & 1234567; }
