/* { dg-do compile } */
/* { dg-options "-march=rvb23p1s64 -mabi=lp64d" } */

#if __riscv_ss != 1013000 || !defined (__riscv_sstc)
#error "Missing mandatory supervisor extension"
#endif
#if defined (__riscv_v) || defined (__riscv_zfhmin) || defined (__riscv_supm)
#error "Unexpected profile defaults"
#endif
#if defined (__riscv_ssccfg) || defined (__riscv_ssctr) \
    || defined (__riscv_ssdbltrp) || defined (__riscv_ssqosid) \
    || defined (__riscv_svrsw60t59b)
#error "Optional extensions enabled by default"
#endif
