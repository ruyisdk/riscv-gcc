/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64imc_xzl0p1 -mabi=lp64 -mcmodel=medany -fno-pic" } */

extern int object;
int *address (void) { return &object; }

/* { dg-final { scan-assembler {l\.aipc\s} } } */
