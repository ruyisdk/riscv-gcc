/* Explicitly typed AME experimental interface.
   Copyright (C) 2026 Free Software Foundation, Inc.
   This file is part of GCC, distributed under GPL version 3 or
   (at your option) any later version.  See COPYING3.

   Under Section 7 of GPL version 3, you are granted additional
   permissions described in the GCC Runtime Library Exception, version
   3.1, as published by the Free Software Foundation.
   See COPYING.RUNTIME for the exception.  */

#ifndef _RISCV_AME_PT_H
#define _RISCV_AME_PT_H

#if !defined (__riscv_xameptb) || __riscv_xameptb != 4000
#error "riscv_ame_pt.h requires the xameptb0p4 toolchain and target"
#endif
#ifdef __riscv_ztt
#error "explicitly typed AME and AME v0.6 cannot be mixed"
#endif

#define __RISCV_AMEPT_ENCODING_REVISION 8
#define __RISCV_AMEPT_RAW_I8 1
#if defined (__riscv_m) || defined (__riscv_zmmul)
#define __RISCV_AMEPT_TYPED_I8 1
#define __RISCV_AMEPT_TYPED_MIXED_I8 1
#define __RISCV_AMEPT_TYPED_I16_I32 1
#define __RISCV_AMEPT_TYPED_I4_I32 1
#define __RISCV_AMEPT_TYPED_I2_I32 1
#define __RISCV_AMEPT_TYPED_ACC_F32_MEMORY 1
#define __RISCV_AMEPT_PARTIAL_ACC_F32_MEMORY 1
#define __RISCV_AMEPT_PARTIAL_ACC_I32_U32_MEMORY 1
#define __RISCV_AMEPT_PARTIAL_I8 1
#define __RISCV_AMEPT_PARTIAL_U8_LOAD 1
#define __RISCV_AMEPT_TYPED_TRANSPOSE_MEMORY 1
#define __RISCV_AMEPT_TYPED_PARTIAL_MEMORY 1
#define __RISCV_AMEPT_TYPED_P6_MEMORY 1
#define __RISCV_AMEPT_INTEGER_OPS 1
#define __RISCV_AMEPT_TYPED_CVT_INT 1
#endif
#if defined (__riscv_flen) && (defined (__riscv_m) || defined (__riscv_zmmul))
#define __RISCV_AMEPT_TYPED_BF16_F32 1
#define __RISCV_AMEPT_TYPED_CVT_FP 1
#define __RISCV_AMEPT_TYPED_FP_MATH 1
#ifdef __riscv_xameptc
#define __RISCV_AMEPT_TYPED_ACC_F32_MATH 1
#endif
#define __RISCV_AMEPT_TYPED_FP4_FP8_F32 1
#define __RISCV_AMEPT_PARTIAL_BF16_F32 1
#ifdef __riscv_xameptn
#define __RISCV_AMEPT_TYPED_MMACCN 1
#endif
#ifdef __riscv_xameptg
#define __RISCV_AMEPT_TYPED_F32X2 1
#define __RISCV_AMEPT_TYPED_CVT_PART_F32X2 1
#define __RISCV_AMEPT_PARTIAL_F32X2 1
#endif
#endif
#define __RISCV_AMEPT_RAW_TYPED_FIELDS 1

enum amept_datatype
{
  AMEPT_I2 = 0, AMEPT_U2, AMEPT_I4, AMEPT_U4, AMEPT_I8, AMEPT_U8,
  AMEPT_I16, AMEPT_U16, AMEPT_I32, AMEPT_U32, AMEPT_I64, AMEPT_U64,
  AMEPT_E2M1 = 16, AMEPT_E2M3, AMEPT_E3M2, AMEPT_E4M3, AMEPT_E5M2,
  AMEPT_E8M0, AMEPT_FP16 = 24, AMEPT_BF16, AMEPT_TF32 = 27,
  AMEPT_FP32, AMEPT_FP64
};

enum amept_multiply_form
{
  AMEPT_MMACC, AMEPT_MMACCN, AMEPT_MMACCS, AMEPT_MMACCS_B16
};

enum amept_convert_kind
{
  AMEPT_M_FROM_M, AMEPT_M_FROM_ACC, AMEPT_ACC_FROM_M, AMEPT_ACC_FROM_ACC
};

enum amept_memory_size
{
  AMEPT_E2, AMEPT_E4, AMEPT_P6, AMEPT_E8, AMEPT_E16, AMEPT_E32, AMEPT_E64
};

enum amept_memory_flags
{
  AMEPT_STORE = 1, AMEPT_TRANSPOSE = 2, AMEPT_ACC_MEMORY = 4, AMEPT_PARTIAL = 8
};

typedef __amept_m_i8_t amept_m_i8_t;
typedef __amept_m_u8_t amept_m_u8_t;
typedef __amept_m_i16_t amept_m_i16_t;
typedef __amept_m_u16_t amept_m_u16_t;
typedef __amept_m_i4_t amept_m_i4_t;
typedef __amept_m_u4_t amept_m_u4_t;
typedef __amept_m_i2_t amept_m_i2_t;
typedef __amept_m_u2_t amept_m_u2_t;
typedef __amept_acc_i32_t amept_acc_i32_t;
typedef __amept_acc_u32_t amept_acc_u32_t;
typedef __amept_m_bf16_t amept_m_bf16_t;
typedef __amept_m_f16_t amept_m_f16_t;
typedef __amept_acc_f32_t amept_acc_f32_t;
#if defined (__riscv_xameptxofp4fp32mm) || defined (__riscv_xameptxofp8fp32mm)
typedef __amept_m_e8m0_t amept_m_e8m0_t;
#if defined (__riscv_m) || defined (__riscv_zmmul)
#define __RISCV_AMEPT_TYPED_BLOCK_SCALE 1
#endif
#endif
typedef __amept_m_e2m1_t amept_m_e2m1_t;
typedef __amept_m_e2m3_t amept_m_e2m3_t;
typedef __amept_m_e3m2_t amept_m_e3m2_t;
typedef __amept_m_e4m3_t amept_m_e4m3_t;
typedef __amept_m_e5m2_t amept_m_e5m2_t;
#ifdef __riscv_xameptg
typedef __amept_m_f32x2_t amept_m_f32x2_t;
typedef __amept_m_tf32x2_t amept_m_tf32x2_t;
#endif
#if defined (__riscv_xamepti16i64mm) || defined (__riscv_xameptfp64mm) \
    || defined (__riscv_xameptfp32fp64mm)
typedef __amept_acc_i64_t amept_acc_i64_t;
typedef __amept_acc_u64_t amept_acc_u64_t;
typedef __amept_acc_f64_t amept_acc_f64_t;
#if defined (__riscv_m) || defined (__riscv_zmmul)
#define __RISCV_AMEPT_TYPED_ACC64 1
#endif
#endif
#ifdef __riscv_xameptfp64mm
typedef __amept_m_f64x4_t amept_m_f64x4_t;
#if defined (__riscv_m) || defined (__riscv_zmmul)
#define __RISCV_AMEPT_TYPED_CVT_PART_F64X4 1
#endif
#endif

/* Raw APIs require constant register selectors and caller-managed liveness.  */
#define __riscv_amept_raw_load_i8 __builtin_riscv_amept_raw_load_i8
#define __riscv_amept_raw_load_t_i8 __builtin_riscv_amept_raw_load_t_i8
#define __riscv_amept_raw_store_i32 __builtin_riscv_amept_raw_store_i32
#define __riscv_amept_raw_zero __builtin_riscv_amept_raw_zero
#define __riscv_amept_raw_mmacc_i8_i32 __builtin_riscv_amept_raw_mmacc_i8_i32
#define __riscv_amept_raw_fence __builtin_riscv_amept_raw_fence
#define __riscv_amept_raw_discard __builtin_riscv_amept_raw_discard

static __inline__ unsigned long
__attribute__ ((__always_inline__, __artificial__))
__riscv_amept_nlenb (void)
{
  return __builtin_riscv_amept_nlenb ();
}

static __inline__ unsigned long
__attribute__ ((__always_inline__, __artificial__))
__riscv_amept_rows (void)
{
  return __builtin_riscv_amept_rows ();
}

/* Zero denotes an unknown geometry.  Compare without overflowing XLEN.  */
static __inline__ unsigned int
__attribute__ ((__always_inline__, __artificial__))
__riscv_amept_row_bits_per_n (void)
{
  unsigned long n = __riscv_amept_rows ();
  unsigned long bytes = __riscv_amept_nlenb ();
  if (n == 0 || bytes == 0 || (bytes & 7) != 0)
    return 0;
  if (bytes / 2 == n)
    return 16;
  if (bytes == n)
    return 8;
  if ((n & 1) == 0 && n / 2 == bytes)
    return 4;
  if ((n & 3) == 0 && n / 4 == bytes)
    return 2;
  return 0;
}

#endif
