/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xameptb0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

__attribute__ ((target ("arch=+xameptn0p4,+xameptg0p4")))
void
normal (void)
{
  __riscv_amept_raw_mmacc (AMEPT_MMACCN, 0, 0, 1, AMEPT_FP32, AMEPT_BF16,
			   AMEPT_BF16, 0, 7, 0, 0, 0, 0);
  __riscv_amept_raw_mmacc (AMEPT_MMACCN, 1, 4, 8, AMEPT_FP32, AMEPT_TF32,
			   AMEPT_FP32, 0, 0, 0, 0, 0, 0);
  __riscv_amept_raw_cvt (AMEPT_M_FROM_ACC, 4, AMEPT_I8, 1, 1, AMEPT_FP32,
			 0, 0, 0, 1);
}

/* { dg-final { scan-assembler {mmaccn\s+acc0\.fp32,m0\.bf16,m1\.bf16,dyn} } } */
/* { dg-final { scan-assembler {mmaccn\s+acc1\.fp32,m4x2\.tf32,m8x2\.fp32,rne} } } */
/* { dg-final { scan-assembler {mcvt\s+m4\[1\]\.int8,acc1\.fp32,rne,sat} } } */
/* { dg-final { scan-assembler-not {\.insn\s} } } */
