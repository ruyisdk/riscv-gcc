/* { dg-do compile } */
/* { dg-options "-march=rv64im_xameptn0p0 -mabi=lp64" } */
/* { dg-error "xameptn requires experimental encoding version 0.4" "" { target *-*-* } 0 } */
int value;
