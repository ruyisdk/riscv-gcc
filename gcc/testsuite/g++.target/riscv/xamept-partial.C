/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xamept0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-partial-body.h"
/* { dg-final { scan-assembler-times "mls\\.pst\\.e8" 2 } } */
/* { dg-final { scan-assembler-times "mls\\.ptst\\.e8" 1 } } */
/* { dg-final { scan-assembler-times "msa\\.pst\\.e32" 2 } } */
/* { dg-final { scan-assembler-times "mls\\.st\\.e8" 1 } } */
/* { dg-final { scan-assembler-times "mls\\.tst\\.e8" 1 } } */
/* { dg-final { scan-assembler-times "msa\\.st\\.e32" 1 } } */
