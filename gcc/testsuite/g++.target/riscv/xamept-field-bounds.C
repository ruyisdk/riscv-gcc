/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xameptc0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-field-bounds.h"
/* { dg-final { scan-assembler-not {,amerows} } } */
/* { dg-final { scan-assembler-times {,amenlenb} 1 } } */
/* { dg-final { scan-assembler-times {ebreak} 2 } } */
/* { dg-final { scan-assembler-times {mls\.pst\.e16\s} 2 } } */
/* { dg-final { scan-assembler {mss\.ptst\.e16\s} } } */
/* { dg-final { scan-assembler {mla\.pst\.e32\s} } } */
