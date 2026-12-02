/* { dg-do compile } */
/* { dg-options "-march=rv64im_xamept0p4 -mabi=lp64 -O2 -ffat-lto-objects" } */
/* These diagnostics are issued during RTL expansion.  */
#include <riscv_ame_pt.h>

void
invalid (unsigned int selector)
{
  __riscv_amept_raw_zero (selector); /* { dg-error "invalid argument" } */
  __riscv_amept_raw_zero (8); /* { dg-error "invalid argument" } */
  __riscv_amept_raw_mmacc_i8_i32 (0, 32, 1); /* { dg-error "invalid argument" } */
}
