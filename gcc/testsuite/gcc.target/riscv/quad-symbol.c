/* { dg-do assemble } */
/* { dg-options "-O2 -march=rv64gcq -mabi=lp64d -mcmodel=medany -fno-pic" } */

static volatile long double value;

long double
exchange_value (long double x)
{
  long double old = value;
  value = x;
  return old;
}
