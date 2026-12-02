#include <riscv_ame_pt.h>

#if __riscv_xamept != 4000 || __RISCV_AMEPT_ENCODING_REVISION != 8
#error unexpected experimental encoding version
#endif
#ifdef __riscv_ztt
#error legacy AME enabled
#endif

unsigned long
query_nlenb (void)
{
  return __riscv_amept_nlenb ();
}

unsigned long
query_twice (void)
{
  unsigned long result = __riscv_amept_nlenb ();
  __riscv_amept_nlenb ();
  return result;
}
