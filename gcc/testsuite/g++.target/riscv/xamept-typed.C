/* { dg-do compile } */
/* { dg-options "-march=rv64im_xamept0p4 -mabi=lp64 -O2" } */
#include "../../gcc.target/riscv/xamept-typed-body.h"
/* { dg-final { scan-assembler-times "mmacc\\t" 4 } } */
/* { dg-final { scan-assembler-times "msa.st.e32\\t" 4 } } */
