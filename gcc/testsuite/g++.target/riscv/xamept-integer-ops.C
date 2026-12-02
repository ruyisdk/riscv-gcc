/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xamept0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-integer-ops-body.h"
/* { dg-final { scan-assembler "madd" } } */
/* { dg-final { scan-assembler "mredmax\\.row" } } */
/* { dg-final { scan-assembler "mredmin\\.col" } } */
/* { dg-final { scan-assembler "mss\\.pst\\.e8" } } */
