#include <riscv_ame_pt.h>

/* Both old destinations stay live.  Neither conversion needs a copy.  */
#define SWAP(T, M)                                                          \
  void swap_##T (void *p, void *q, long ld)                                \
  {                                                                         \
    amept_m_##M##_t x = __riscv_amept_load_##M (p, ld);                     \
    amept_acc_##T##_t y = __riscv_amept_load_acc_##T (q, ld);               \
    amept_m_##M##_t z = __riscv_amept_cvt_part_##T##_##M (x, y, 0, 0);      \
    amept_acc_##T##_t w = __riscv_amept_cvt_part_##M##_##T (y, x, 0, 0);    \
    __riscv_amept_store_##M (p, z, ld);                                     \
    __riscv_amept_store_##T (q, w, ld);                                     \
    __riscv_amept_store_##M (q, x, ld);                                     \
    __riscv_amept_store_##T (p, y, ld);                                     \
  }

SWAP (f32, f32x2)
SWAP (f64, f64x4)
SWAP (i32, i16)

void
unpack (void *p, void *q, long ld, volatile int *v)
{
  amept_m_i4_t x = __riscv_amept_load_i4 (p, ld);
  amept_acc_i32_t y = __riscv_amept_load_acc_i32 (q, ld);
  amept_acc_i32_t z = __riscv_amept_cvt_part_i4_i32 (((void) (*v = 1), y),
                                                     x, 0, 3);
  __riscv_amept_store_i32 (q, y, ld);
  __riscv_amept_store_i32 (p, z, ld);
}
