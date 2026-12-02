#include <riscv_ame_pt.h>

void
kernel (const signed char *a, const signed char *b, unsigned int *c,
	unsigned long stride)
{
  __riscv_amept_raw_fence ();
  __riscv_amept_raw_load_i8 (0, a, stride);
  __riscv_amept_raw_load_t_i8 (31, b, 0);
  __riscv_amept_raw_zero (7);
  __riscv_amept_raw_mmacc_i8_i32 (7, 0, 31);
  __riscv_amept_raw_store_i32 (7, c, stride);
  __riscv_amept_raw_fence ();
  __riscv_amept_raw_discard ();
}
