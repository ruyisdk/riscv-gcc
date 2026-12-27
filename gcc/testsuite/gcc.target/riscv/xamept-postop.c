/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32imf_xameptc0p4_xameptg0p4 -mabi=ilp32" } */
#include "xamept-postop.h"
/* { dg-final { scan-assembler {mcvt\s+m[0-9]+\[3\]\.int4,acc[0-7]\.fp32,rne,sat} } } */
/* { dg-final { scan-assembler-times {mexp2\s} 2 } } */
/* { dg-final { scan-assembler-times {mfma\s} 2 } } */
/* { dg-final { scan-assembler-times {mredmax\.row\s} 1 } } */
