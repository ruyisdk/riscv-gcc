/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xameptc0p4_xameptfp64mm0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-full-write.h"
/* { dg-final { scan-assembler-times {mcvt\s} 7 } } */
/* { dg-final { scan-assembler {mcvt\s+acc[0-7]\.int32,m[0-9]+\[3\]\.int4,sat} } } */
/* { dg-final { scan-assembler {\msw\s+[a-z0-9]+,0\(a3\)} } } */
