/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32imf_xameptg0p4 -mabi=ilp32" } */
#include "xamept-fp-tail-body.h"
/* { dg-final { scan-assembler {mls\.pst\.e16\s+m[0-9]+,} } } */
/* { dg-final { scan-assembler {mls\.ptst\.e16\s+m[0-9]+,} } } */
/* { dg-final { scan-assembler {mls\.pst\.e32\s+m[0-9]+x2,} } } */
/* { dg-final { scan-assembler {mls\.ptst\.e32\s+m[0-9]+x2,} } } */
/* { dg-final { scan-assembler-times {msa\.pst\.e32\s+acc[0-7],} 2 } } */
