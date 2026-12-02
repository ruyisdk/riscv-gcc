/* { dg-do assemble } */
/* { dg-options "-O2 -march=rv64imf_xameptg0p4 -mabi=lp64" } */
#include "../../gcc.target/riscv/xamept-typed-fp-body.h"

void probe (amept_acc_i32_t *) {}
void probe (amept_acc_f32_t *) {}
void probe (amept_m_i8_t *) {}
void probe (amept_m_bf16_t *) {}
void probe (amept_m_f32x2_t *) {}
