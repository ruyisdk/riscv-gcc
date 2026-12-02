/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32im_xameptfp32fp64mm0p4_xameptfp64mm0p4_xamepti16i64mm0p4 -mabi=ilp32" } */
#include "xamept-acc64-body.h"
/* { dg-final { scan-assembler {mmacc\s+acc[0246]\.int64,m[0-9]+\.int16,m[0-9]+\.uint16} } } */
/* { dg-final { scan-assembler {mmacc\s+acc[0246]\.fp64,m[0-9]+x2\.tf32,m[0-9]+x2\.fp32} } } */
/* { dg-final { scan-assembler {mmacc\s+acc[0246]\.fp64,m[0-9]+x4\.fp64,m[0-9]+x4\.fp64} } } */
