/* { dg-do compile } */
/* { dg-options "-march=rv64i_xamept0p3 -mabi=lp64" } */
/* { dg-error "xamept requires experimental encoding version 0.4" "" { target *-*-* } 0 } */
int value;
