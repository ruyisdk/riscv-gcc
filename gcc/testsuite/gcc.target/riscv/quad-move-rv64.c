/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64gcq -mabi=lp64q" } */

#include "quad-move.h"

/* { dg-final { scan-assembler {\mfadd\.q\M} } } */
/* { dg-final { scan-assembler {\mfcvt\.q\.w\M} } } */
