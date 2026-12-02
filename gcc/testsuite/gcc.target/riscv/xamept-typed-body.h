#include <riscv_ame_pt.h>

extern void helper (void);

__attribute__((noipa)) void
typed_tile (const void *a, const void *b, void *c, long stride)
{
  __riscv_amept_raw_fence ();
  amept_m_i8_t x = __riscv_amept_load_i8 (a, stride);
  amept_m_i8_t y = __riscv_amept_load_t_i8 (b, stride);
  amept_acc_i32_t acc = __riscv_amept_zero_i32 ();
  acc = __riscv_amept_mmacc_i8_i32 (acc, x, y);
  __riscv_amept_store_i32 (c, acc, stride);
  __riscv_amept_raw_fence ();
}

__attribute__((noipa)) void
typed_copy (const void *a, const void *b, void *c, long stride)
{
  amept_m_i8_t x = __riscv_amept_load_i8 (a, stride);
  amept_m_i8_t y = x;
  x = __riscv_amept_load_i8 (b, stride);
  amept_acc_i32_t acc = __riscv_amept_zero_i32 ();
  acc = __riscv_amept_mmacc_i8_i32 (acc, x, y);
  __riscv_amept_store_i32 (c, acc, stride);
}

__attribute__((noipa)) void
typed_call (const void *a, const void *b, void *c, long stride)
{
  amept_m_i8_t x = __riscv_amept_load_i8 (a, stride);
  amept_m_i8_t y = __riscv_amept_load_i8 (b, stride);
  amept_acc_i32_t acc = __riscv_amept_zero_i32 ();
  helper ();
  acc = __riscv_amept_mmacc_i8_i32 (acc, x, y);
  __riscv_amept_store_i32 (c, acc, stride);
}

__attribute__((noipa)) void
typed_loop (const void *a, const void *b, void *c, long stride, int count)
{
  amept_m_i8_t x = __riscv_amept_load_i8 (a, stride);
  amept_m_i8_t y = __riscv_amept_load_i8 (b, stride);
  amept_acc_i32_t acc = __riscv_amept_zero_i32 ();
#pragma GCC unroll 1
  for (int i = 0; i < count; ++i)
    acc = __riscv_amept_mmacc_i8_i32 (acc, x, y);
  __riscv_amept_store_i32 (c, acc, stride);
}
