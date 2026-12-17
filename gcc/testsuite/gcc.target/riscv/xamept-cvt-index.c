/* { dg-do compile } */
/* { dg-options "-O2 -march=rv64im_xameptb0p4 -mabi=lp64 -mamept-row-bits-per-n=8 -ffat-lto-objects" } */
#include <riscv_ame_pt.h>

void
bad (void *p, long ld, unsigned slot)
{
  amept_acc_i32_t a = __riscv_amept_zero_i32 ();
  amept_m_i8_t m = __riscv_amept_load_i8 (p, ld);
  __riscv_amept_cvt_part_i32_i8 (m, a, 2, 0); /* { dg-error "conversion index 1" } */
  __riscv_amept_cvt_part_i8_i32 (a, m, 0, slot); /* { dg-error "conversion index 2" } */
  __riscv_amept_cvt_part_i8_i32 (a, m, 2, 1); /* { dg-error "conversion index 1" } */
  __riscv_amept_cvt_i32_i16 (a); /* { dg-error "whole-tile conversion" } */
}
