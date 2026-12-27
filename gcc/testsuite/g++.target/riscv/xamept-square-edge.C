/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xameptc0p4_xameptg0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-square-edge.h"
/* { dg-final { scan-assembler-times {,amerows} 5 } } */
/* { dg-final { scan-assembler-times {,amenlenb} 1 } } */
/* { dg-final { scan-assembler-times {ebreak} 6 } } */
/* { dg-final { scan-assembler-times {mls\.pst\.e16\s} 2 } } */
/* { dg-final { scan-assembler-times {mls\.tst\.e16\s} 1 } } */
/* { dg-final { scan-assembler {mla\.pst\.e32\s} } } */
/* { dg-final { scan-assembler {mls\.ptst\.e32\s} } } */
