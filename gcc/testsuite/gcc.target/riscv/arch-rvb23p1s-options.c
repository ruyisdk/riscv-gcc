/* { dg-do compile } */
/* { dg-options "-march=rvb23p1s64_ssccfg_ssctr_ssdbltrp_ssqosid_svrsw60t59b -mabi=lp64d" } */

#if !defined (__riscv_ssccfg) || !defined (__riscv_ssctr) \
    || !defined (__riscv_ssdbltrp) || !defined (__riscv_ssqosid) \
    || !defined (__riscv_svrsw60t59b)
#error "Missing requested profile option"
#endif
