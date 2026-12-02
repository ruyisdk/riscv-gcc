/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32im_xameptxnofp8fp32mm0p4 -mabi=ilp32" } */
#include "xamept-scaled-body.h"
/* { dg-final { scan-assembler {mmaccs\s+acc[0-7]\.fp32,m[0-9]+\.e4m3,m[0-9]+\.e5m2,sc0a\[0\],sc0b\[1\]} } } */
/* { dg-final { scan-assembler {mmaccs\.b16\s+acc[0-7]\.fp32,m[0-9]+\.e5m2,m[0-9]+\.e4m3,sc0a\[2\],sc0b\[3\]} } } */
