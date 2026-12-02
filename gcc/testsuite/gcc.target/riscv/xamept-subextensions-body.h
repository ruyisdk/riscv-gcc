#include <riscv_ame_pt.h>

void
wide_and_scaled (void *p, long ld)
{
  __riscv_amept_raw_memory (AMEPT_ACC_MEMORY, 0, AMEPT_E64, 0, p, ld);
  __riscv_amept_raw_mmacc (AMEPT_MMACC, 0, 4, 8, AMEPT_FP64,
                          AMEPT_FP64, AMEPT_FP64, 0, 7, 0, 0, 0, 0);
  __riscv_amept_raw_mmacc (AMEPT_MMACC, 2, 4, 8, AMEPT_FP64,
                          AMEPT_FP32, AMEPT_TF32, 0, 0, 0, 0, 0, 0);
  __riscv_amept_raw_mmacc (AMEPT_MMACC, 4, 4, 8, AMEPT_I64,
                          AMEPT_I16, AMEPT_U16, 0, 0, 0, 0, 0, 0);
  __riscv_amept_raw_memory (0, 0, AMEPT_E8, 0, p, ld);
  __riscv_amept_raw_memory (0, 1, AMEPT_E8, 0, p, ld);
  __riscv_amept_raw_mmacc (AMEPT_MMACCS, 0, 4, 8, AMEPT_FP32,
                          AMEPT_E4M3, AMEPT_E5M2, 1, 0, 0, 0, 1, 2);
  __riscv_amept_raw_mmacc (AMEPT_MMACCS_B16, 1, 4, 8, AMEPT_FP32,
                          AMEPT_E2M1, AMEPT_E2M1, 2, 7, 0, 1, 0, 3);
}
