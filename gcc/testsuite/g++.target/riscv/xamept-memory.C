/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64imf_xameptg0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-memory.h"
/* { dg-final { scan-assembler {mls\.ptst\.e4\s} } } */
/* { dg-final { scan-assembler {mss\.ptst\.e4\s} } } */
/* { dg-final { scan-assembler {mls\.pst\.p6\s} } } */
/* { dg-final { scan-assembler {mss\.st\.p6\s} } } */
/* { dg-final { scan-assembler {mla\.ptst\.e32\s} } } */
/* { dg-final { scan-assembler {msa\.tst\.e32\s} } } */
/* { dg-final { scan-assembler {mss\.tst\.e32\s+m[0-9]+x2,} } } */
/* { dg-final { scan-assembler-times {,amerows} 1 } } */
/* { dg-final { scan-assembler-times {,amenlenb} 1 } } */
/* { dg-final { scan-assembler-times {ebreak} 1 } } */
