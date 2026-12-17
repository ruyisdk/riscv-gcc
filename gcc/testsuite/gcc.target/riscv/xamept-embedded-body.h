#include <riscv_ame_pt.h>
#if __riscv_xameptb != 4000 || defined (__riscv_xameptc) || defined (__riscv_xamepte)
#error "expected Base AME only"
#endif

extern void helper (void);

void
short_rows (void *p, long ld, unsigned long rows, unsigned long cols)
{
  amept_m_i8_t x = __riscv_amept_load_partial_i8 (p, ld, rows, cols);
  amept_acc_i32_t acc = __riscv_amept_zero_i32 ();
  helper ();
  acc = __riscv_amept_mmacc_i8_i32 (acc, x, x);
  __riscv_amept_store_partial_i32 (p, acc, ld, rows, rows);
}

void
acc_part (void)
{
  __riscv_amept_raw_cvt (AMEPT_M_FROM_ACC, 4, AMEPT_I8, 0,
                        0, AMEPT_I32, 7, 0, 0, 1);
}
