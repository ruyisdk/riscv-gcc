#include <riscv_ame_pt.h>

#if !defined (__riscv_xameptg) || !defined (__riscv_xameptb) || defined (__riscv_xameptc)
#error "A group requires Base, not Core"
#endif

void
update_parts (void *p, void *q, long ld)
{
  amept_m_f32x2_t m = __riscv_amept_load_f32x2 (p, ld);
  amept_acc_f32_t a = __riscv_amept_load_acc_f32 (q, ld);
  m = __riscv_amept_cvt_part_f32_f32x2 (m, a, 0, 3);
  a = __riscv_amept_cvt_part_f32x2_f32 (a, m, 2, 0);
  __riscv_amept_store_f32 (q, a, ld);
}

#ifdef __RISCV_AMEPT_TYPED_CVT_PART_F64X4
void
update_pair (void *p, void *q, long ld)
{
  amept_m_f64x4_t m = __riscv_amept_load_f64x4 (p, ld);
  amept_acc_f64_t a = __riscv_amept_load_acc_f64 (q, ld);
  m = __riscv_amept_cvt_part_f64_f64x4 (m, a, 0, 3);
  a = __riscv_amept_cvt_part_f64x4_f64 (a, m, 2, 0);
  __riscv_amept_store_f64 (q, a, ld);
}
#endif
