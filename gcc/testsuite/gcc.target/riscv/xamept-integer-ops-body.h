#include <riscv_ame_pt.h>

#if !__RISCV_AMEPT_INTEGER_OPS
#error missing_integer_operations
#endif

#ifdef __cplusplus
extern "C" {
#endif
extern void helper (void);

__attribute__((noipa)) void
typed_ops (const void *a, const void *b, void *out, long stride,
           unsigned long rows, unsigned long columns)
{
  amept_m_i8_t x = __riscv_amept_load_i8 (a, stride);
  amept_m_i8_t y = __riscv_amept_load_i8 (b, stride);
#define BINARY(NAME) \
  __riscv_amept_store_i8 (out, __riscv_amept_##NAME##_i8 (x, y), stride)
  BINARY (add);
  BINARY (sub);
  BINARY (mul);
  BINARY (max);
  BINARY (min);
#undef BINARY
  __riscv_amept_store_i8 (out, __riscv_amept_neg_i8 (x), stride);
  __riscv_amept_store_partial_i8 (out, __riscv_amept_abs_i8 (y), stride,
                                 rows, columns);
  amept_acc_i32_t z = __riscv_amept_zero_i32 ();
  amept_acc_i32_t p = __riscv_amept_mmacc_i8_i32 (z, x, y);
  amept_acc_i32_t q = __riscv_amept_add_acc_i32 (p, z);
  q = __riscv_amept_mul_acc_i32 (q, p);
#define REDUCE(NAME) \
  q = __riscv_amept_##NAME##_i32 (q, p)
  REDUCE (redmax_row);
  REDUCE (redmax_col);
  REDUCE (redmin_row);
  REDUCE (redmin_col);
#undef REDUCE
  __riscv_amept_store_i32 (out, q, stride);
}

__attribute__((noipa)) void
typed_ops_call (const void *a, const void *b, void *out, long stride)
{
  amept_m_i8_t x = __riscv_amept_load_i8 (a, stride);
  amept_m_i8_t y = __riscv_amept_load_i8 (b, stride);
  x = __riscv_amept_add_i8 (x, y);
  amept_acc_i32_t p = __riscv_amept_zero_i32 ();
  p = __riscv_amept_mmacc_i8_i32 (p, x, y);
  helper ();
  __riscv_amept_store_i8 (out, __riscv_amept_neg_i8 (x), stride);
  p = __riscv_amept_redmin_col_i32 (p, p);
  __riscv_amept_store_i32 (out, p, stride);
}

__attribute__((noipa)) void
typed_red_live (const void *a, const void *b, void *out, long stride)
{
  amept_m_i8_t x = __riscv_amept_load_i8 (a, stride);
  amept_m_i8_t y = __riscv_amept_load_i8 (b, stride);
  amept_acc_i32_t p = __riscv_amept_zero_i32 ();
  amept_acc_i32_t q = __riscv_amept_zero_i32 ();
  p = __riscv_amept_mmacc_i8_i32 (p, x, x);
  q = __riscv_amept_mmacc_i8_i32 (q, y, y);
  amept_acc_i32_t r = __riscv_amept_redmax_row_i32 (p, q);
  __riscv_amept_store_i32 (out, r, stride);
  __riscv_amept_store_i32 (out, p, stride);
  __riscv_amept_store_i32 (out, q, stride);
}

#ifdef __cplusplus
}
#endif
