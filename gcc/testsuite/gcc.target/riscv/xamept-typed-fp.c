/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32imf_xameptg0p4 -mabi=ilp32" } */
#include "xamept-typed-fp-body.h"
/* { dg-final { scan-assembler {mmacc\s+acc[0-7]\.fp32,m[0-9]+\.bf16,m[0-9]+\.bf16} } } */
/* { dg-final { scan-assembler {mmacc\s+acc[0-7]\.fp32,m[0-9]+x2\.fp32,m[0-9]+x2\.fp32} } } */
