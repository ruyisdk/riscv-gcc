/* { dg-do compile } */
/* { dg-options "-O2 -march=rv32gcq -mabi=ilp32d" } */

#include "quad-move.h"

/* { dg-final { scan-assembler {\mfadd\.q\M} } } */
