#include <riscv_ame_pt.h>

#define TILE(T) \
void tail_##T (const void *a, const void *b, float *c, long ld, \
	       unsigned long m, unsigned long n, unsigned long k) \
{ \
  amept_m_##T##_t x = __riscv_amept_load_partial_##T (a, ld, m, k); \
  amept_m_##T##_t y = __riscv_amept_load_t_partial_##T (b, ld, n, k); \
  amept_acc_f32_t acc = __riscv_amept_zero_f32 (); \
  acc = __riscv_amept_mmacc_##T##_f32 (acc, x, y); \
  __riscv_amept_store_partial_f32 (c, acc, ld, m, n); \
}

TILE (bf16)
TILE (f32x2)
#undef TILE
