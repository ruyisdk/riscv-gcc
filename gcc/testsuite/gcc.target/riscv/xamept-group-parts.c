/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32imf_xameptg0p4 -mabi=ilp32 -mamept-row-bits-per-n=4" } */
#include "xamept-group-parts.h"
/* { dg-final { scan-assembler-times {,amerows} 1 } } */
/* { dg-final { scan-assembler {,amenlenb} } } */
/* { dg-final { scan-assembler {ebreak} } } */
/* { dg-final { scan-assembler {mcvt\s+m[0-9]+x2\.fp32,acc[0-3]\[3\]\.fp32,rne} } } */
/* { dg-final { scan-assembler {mcvt\s+acc[0-3]\[2\]\.fp32,m[0-9]+x2\.fp32,rne} } } */
/* { dg-final { scan-assembler-not {acc[4-7]} } } */
