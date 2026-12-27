#include <riscv_ame_pt.h>

#if __riscv_xlen == 32
typedef unsigned short stride_t;
typedef unsigned char count_t;
#else
typedef unsigned int stride_t;
typedef unsigned short count_t;
#endif

void
bounded (const void *p, void *q, stride_t ld, count_t r, count_t c)
{
  amept_m_i16_t x = __riscv_amept_load_partial_i16 (p, ld, r, c);
  __riscv_amept_store_t_partial_i16 (q, x, ld, r, c);
}

void
masked (const void *p, void *q, unsigned long ld, unsigned long r,
        unsigned long c)
{
  amept_acc_i32_t x = __riscv_amept_load_partial_acc_i32 (p, ld & 255,
                                                         r & 63, c & 63);
  __riscv_amept_store_i32 (q, x, ld);
}

/* No bound on the column count.  Signed negative LD is also out of range.  */
void
unbounded (const void *p, void *q, long ld, count_t r, unsigned long c)
{
  amept_m_i16_t x = __riscv_amept_load_partial_i16 (p, ld, r, c);
  __riscv_amept_store_i16 (q, x, ld);
}
