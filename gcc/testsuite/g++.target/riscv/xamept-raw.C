/* { dg-do compile } */
/* { dg-options "-march=rv64im_xamept0p4 -mabi=lp64 -O2" } */
#include "../../gcc.target/riscv/xamept-raw-body.h"
/* { dg-final { scan-assembler-times "mls\\.st\\.e8" 1 } } */
/* { dg-final { scan-assembler-times "mls\\.tst\\.e8" 1 } } */
/* { dg-final { scan-assembler-times "mmacc\\tacc7.int32,m0.int8,m31.int8" 1 } } */
/* { dg-final { scan-assembler-times "msa\\.st\\.e32" 1 } } */
/* { dg-final { scan-assembler-times "fence\\tiorw,iorw" 2 } } */
/* { dg-final { scan-assembler-times "mdiscard" 1 } } */
