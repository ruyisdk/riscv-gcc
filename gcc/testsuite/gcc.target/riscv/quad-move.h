typedef long double quad;

quad
add (quad a, quad b)
{
  return a + b;
}

quad
move (quad *dst, const quad *src, quad value)
{
  *dst = value;
  return *src;
}

quad
zero (void)
{
  return 0.0L;
}
