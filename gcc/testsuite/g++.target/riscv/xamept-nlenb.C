/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64i_xamept0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-nlenb-body.h"
/* { dg-final { scan-assembler-times {csrr\t[^,]+,amenlenb} 3 } } */
/* { dg-final { scan-assembler "xamept0p4" } } */
