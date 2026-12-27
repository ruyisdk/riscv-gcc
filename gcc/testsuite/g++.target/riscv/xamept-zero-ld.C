/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xameptc0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-zero-ld.h"
/* { dg-final { scan-assembler-times {\),zero} 6 } } */
/* { dg-final { scan-assembler {mls\.tst\.e16\s} } } */
/* { dg-final { scan-assembler {mss\.st\.e16\s} } } */
/* { dg-final { scan-assembler {mls\.pst\.e16\s} } } */
/* { dg-final { scan-assembler {mss\.ptst\.e16\s} } } */
/* { dg-final { scan-assembler {mls\.pst\.e8\s} } } */
/* { dg-final { scan-assembler-times {ebreak} 1 } } */
