/* { dg-do compile } */
/* { dg-options "-march=rv64im_xamept0p4 -mabi=lp64 -std=c++11" } */
#include <riscv_ame_pt.h>

void empty_init ()
{
  amept_m_i8_t value = {}; /* { dg-error "brace-enclosed initializer for opaque type" } */
  (void) value;
}

void value_init ()
{
  auto value = amept_m_i8_t (); /* { dg-error "value-initialization of opaque type" } */
  (void) value;
}
