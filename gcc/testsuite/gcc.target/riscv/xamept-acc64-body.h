#include <riscv_ame_pt.h>

#ifdef __cplusplus
extern "C" {
#endif
void opaque (void);

#define KERNEL(NAME, D, A, B)						\
void probe_##NAME (void *p, void *q, void *out, long ld)		\
{									\
  amept_m_##A##_t a = __riscv_amept_load_##A (p, ld);			\
  amept_m_##B##_t b = __riscv_amept_load_t_##B (q, ld);		\
  amept_acc_##D##_t d = __riscv_amept_zero_##D ();			\
  d = __riscv_amept_mmacc_##NAME (d, a, b);				\
  opaque ();								\
  d = __riscv_amept_mmacc_##NAME (d, a, b);				\
  __riscv_amept_store_##D (out, d, ld);					\
}
#ifdef __riscv_xamepti16i64mm
KERNEL (i16_i64, i64, i16, i16)
KERNEL (u16_i64, i64, u16, u16)
KERNEL (i16_u16_i64, i64, i16, u16)
KERNEL (u16_i16_i64, i64, u16, i16)
KERNEL (i16_u64, u64, i16, i16)
KERNEL (u16_u64, u64, u16, u16)
KERNEL (i16_u16_u64, u64, i16, u16)
KERNEL (u16_i16_u64, u64, u16, i16)
#endif
#ifdef __riscv_xameptfp32fp64mm
KERNEL (f32x2_f64, f64, f32x2, f32x2)
KERNEL (tf32x2_f64, f64, tf32x2, tf32x2)
KERNEL (tf32x2_f32x2_f64, f64, tf32x2, f32x2)
KERNEL (f32x2_tf32x2_f64, f64, f32x2, tf32x2)
#endif
#ifdef __riscv_xameptfp64mm
KERNEL (f64x4_f64, f64, f64x4, f64x4)
#endif
#undef KERNEL

#ifdef __cplusplus
}
#endif
