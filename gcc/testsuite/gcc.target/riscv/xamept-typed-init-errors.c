/* { dg-do compile } */
/* { dg-options "-march=rv64im_xamept0p4 -mabi=lp64" } */
#include <riscv_ame_pt.h>

void empty_init (void)
{
  amept_m_i8_t value = {}; /* { dg-error "empty initializer for opaque type" } */
  (void) value;
}
