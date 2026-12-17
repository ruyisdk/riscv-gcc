;; Explicitly typed AME experimental instructions.
;; Copyright (C) 2026 Free Software Foundation, Inc.
;; This file is part of GCC, distributed under GPL version 3 or
;; (at your option) any later version.  See COPYING3.

(define_mode_iterator AMEPT_VALUE [AMEPTM1 AMEPTM2 AMEPTM4 AMEPTA1 AMEPTA2])
(define_mode_iterator AMEPT_ONE [AMEPTM1 AMEPTA1])
(define_mode_iterator AMEPT_GROUP [AMEPTM2 AMEPTM4 AMEPTA2])
(define_mode_attr amept_group
  [(AMEPTM1 "") (AMEPTM2 "x2") (AMEPTM4 "x4") (AMEPTA1 "") (AMEPTA2 "")])
(define_mode_attr amept_copybits
  [(AMEPTM1 "16") (AMEPTM2 "16") (AMEPTM4 "16")
   (AMEPTA1 "32") (AMEPTA2 "32")])
(define_mode_attr amept_copylen
  [(AMEPTM2 "8") (AMEPTM4 "8") (AMEPTA2 "16")])
(define_mode_attr amept_reg
  [(AMEPTM1 "Wam") (AMEPTM2 "Wam") (AMEPTM4 "Wam")
   (AMEPTA1 "Waa") (AMEPTA2 "Waa")])
(define_mode_attr amept_nregs
  [(AMEPTM1 "1") (AMEPTM2 "2") (AMEPTM4 "4") (AMEPTA1 "1") (AMEPTA2 "2")])
(define_mode_attr amept_load [(AMEPTM1 "mls.1r") (AMEPTA1 "mla.1r")])
(define_mode_attr amept_store [(AMEPTM1 "mss.1r") (AMEPTA1 "msa.1r")])
(define_mode_attr amept_int_type [(AMEPTM1 "int8") (AMEPTA1 "int32")])
(define_mode_attr amept_int_name [(AMEPTM1 "i8") (AMEPTA1 "acc_i32")])

(define_expand "mov<mode>"
  [(set (match_operand:AMEPT_VALUE 0 "nonimmediate_operand")
        (match_operand:AMEPT_VALUE 1 "general_operand"))]
  "TARGET_XAMEPTB"
{
  if (riscv_legitimize_move (<MODE>mode, operands[0], operands[1]))
    DONE;
  if (<amept_nregs> > 1)
    {
      if (!(TARGET_MUL || TARGET_ZMMUL)
          && (MEM_P (operands[0]) || MEM_P (operands[1])))
        {
          error ("AMEPT group memory moves require %<m%> or %<zmmul%>");
          DONE;
        }
      emit_insn (gen_riscv_amept_whole (<MODE>mode, Pmode,
                                      operands[0], operands[1]));
      DONE;
    }
})

(define_insn "*amept_whole_<mode>"
  [(set (match_operand:AMEPT_ONE 0 "nonimmediate_operand" "=<amept_reg>,<amept_reg>,m")
        (match_operand:AMEPT_ONE 1 "nonimmediate_operand" "<amept_reg>,m,<amept_reg>"))]
  "TARGET_XAMEPTB"
{
  if (which_alternative == 0)
    return "mcvt\t%0.uint<amept_copybits>,%1.uint<amept_copybits>";
  operands[2] = XEXP (operands[which_alternative == 1 ? 1 : 0], 0);
  return which_alternative == 1
    ? "<amept_load>\t%0,(%2)" : "<amept_store>\t%1,(%2)";
}
  [(set_attr "type" "multi,load,store")
   (set_attr "length" "8,4,4")])

(define_insn_and_split "@riscv_amept_whole_<AMEPT_GROUP:mode><P:mode>"
  [(set (match_operand:AMEPT_GROUP 0 "nonimmediate_operand" "=<amept_reg>,<amept_reg>,m")
        (match_operand:AMEPT_GROUP 1 "nonimmediate_operand" "<amept_reg>,m,<amept_reg>"))
   (clobber (match_scratch:P 2 "=X,&r,&r"))
   (clobber (match_scratch:P 3 "=X,&r,&r"))]
  "TARGET_XAMEPTB && <P:MODE>mode == Pmode"
{
  if (which_alternative != 0)
    return "#";
  if (<AMEPT_GROUP:MODE>mode == AMEPTA2mode)
    {
      operands[2] = gen_rtx_REG (AMEPTA1mode, REGNO (operands[0]) + 1);
      operands[3] = gen_rtx_REG (AMEPTA1mode, REGNO (operands[1]) + 1);
      return "mcvt\t%0.uint32,%1.uint32\n\tmcvt\t%2.uint32,%3.uint32";
    }
  return "mcvt\t%0<amept_group>.uint16,%1<amept_group>.uint16";
}
  "&& reload_completed && (MEM_P (operands[0]) || MEM_P (operands[1]))"
  [(const_int 0)]
{
  riscv_amept_split_whole_move (operands);
  DONE;
}
  [(set_attr "type" "multi")
   (set_attr "length" "<amept_copylen>,64,64")])

(define_insn "riscv_amept_nlenb<mode>"
  [(set (match_operand:P 0 "register_operand" "=r")
        (unspec_volatile:P [(const_int 0)] UNSPECV_AMEPT_NLENB))]
  "TARGET_XAMEPTB"
  "csrr\t%0,amenlenb"
  [(set_attr "type" "arith")
   (set_attr "length" "4")])

(define_insn "@riscv_amept_stack_check<mode>"
  [(trap_if (match_operator 0 "comparison_operator"
              [(match_operand:P 1 "register_operand" "r")
               (match_operand:P 2 "register_operand" "r")])
            (const_int 0))]
  "TARGET_XAMEPTB"
  "b%r0\t%1,%2,1f\n\tebreak\n1:"
  [(set_attr "type" "trap")
   (set (attr "length") (if_then_else (match_test "TARGET_RVC")
                           (const_int 6) (const_int 8)))])

(define_insn "riscv_amept_rows<mode>"
  [(set (match_operand:P 0 "register_operand" "=r")
        (unspec_volatile:P [(const_int 0)] UNSPECV_AMEPT_ROWS))]
  "TARGET_XAMEPTB"
  "csrr\t%0,amerows"
  [(set_attr "type" "arith") (set_attr "length" "4")])

(define_int_iterator AMEPT_LOAD
  [UNSPECV_AMEPT_LOAD_I8 UNSPECV_AMEPT_LOAD_T_I8])
(define_int_attr amept_load_name
  [(UNSPECV_AMEPT_LOAD_I8 "load_i8")
   (UNSPECV_AMEPT_LOAD_T_I8 "load_t_i8")])
(define_int_attr amept_load_asm
  [(UNSPECV_AMEPT_LOAD_I8 "mls.st.e8")
   (UNSPECV_AMEPT_LOAD_T_I8 "mls.tst.e8")])

;; Raw selectors are caller-managed.  Keep their state operations ordered
;; with each other and with ordinary memory accesses.
(define_insn "riscv_amept_raw_<amept_load_name><mode>"
  [(unspec_volatile
     [(match_operand:SI 0 "amept_m_selector_operand" "n")
      (match_operand:P 1 "register_operand" "r")
      (match_operand:P 2 "register_operand" "r")] AMEPT_LOAD)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "<amept_load_asm>\tm%0,(%1),%2"
  [(set_attr "type" "load")
   (set_attr "length" "4")])

(define_insn "riscv_amept_raw_store_i32<mode>"
  [(unspec_volatile
     [(match_operand:SI 0 "amept_acc_selector_operand" "n")
      (match_operand:P 1 "register_operand" "r")
      (match_operand:P 2 "register_operand" "r")] UNSPECV_AMEPT_STORE_I32)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "msa.st.e32\tacc%0,(%1),%2"
  [(set_attr "type" "store")
   (set_attr "length" "4")])

(define_insn "riscv_amept_raw_zero"
  [(unspec_volatile
     [(match_operand:SI 0 "amept_acc_selector_operand" "n")] UNSPECV_AMEPT_ZERO)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mzero\tacc%0"
  [(set_attr "type" "multi")
   (set_attr "length" "4")])

(define_insn "riscv_amept_raw_mmacc_i8_i32"
  [(unspec_volatile
     [(match_operand:SI 0 "amept_acc_selector_operand" "n")
      (match_operand:SI 1 "amept_m_selector_operand" "n")
      (match_operand:SI 2 "amept_m_selector_operand" "n")]
     UNSPECV_AMEPT_MMACC_I8_I32)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mmacc\tacc%0.int32,m%1.int8,m%2.int8"
  [(set_attr "type" "multi")
   (set_attr "length" "4")])

(define_insn "riscv_amept_raw_fence"
  [(unspec_volatile [(const_int 0)] UNSPECV_AMEPT_FENCE)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "fence\tiorw,iorw"
  [(set_attr "type" "multi")
   (set_attr "length" "4")])

(define_insn "riscv_amept_raw_discard"
  [(unspec_volatile [(const_int 0)] UNSPECV_AMEPT_DISCARD)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mdiscard"
  [(set_attr "type" "multi")
   (set_attr "length" "4")])

(define_int_iterator AMEPT_RAW_WORD
  [UNSPECV_AMEPT_RAW_WORD32 UNSPECV_AMEPT_RAW_WORD64])
(define_int_attr amept_word_bits
  [(UNSPECV_AMEPT_RAW_WORD32 "32") (UNSPECV_AMEPT_RAW_WORD64 "64")])
(define_int_attr amept_word_bytes
  [(UNSPECV_AMEPT_RAW_WORD32 "4") (UNSPECV_AMEPT_RAW_WORD64 "8")])

(define_insn "riscv_amept_raw_word<amept_word_bits>"
  [(unspec_volatile [(match_operand 0 "const_int_operand" "n")] AMEPT_RAW_WORD)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
{
  return riscv_amept::output_raw_word (operands[0], <amept_word_bytes> == 4);
}
  [(set_attr "type" "multi") (set_attr "length" "<amept_word_bytes>")])

(define_insn "riscv_amept_raw_memory<mode>"
  [(unspec_volatile [(match_operand 0 "const_int_operand" "n")
                    (match_operand:P 1 "register_operand" "r")
                    (match_operand:P 2 "register_operand" "r")]
                   UNSPECV_AMEPT_RAW_MEMORY)
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
{
  return riscv_amept::output_raw_memory (operands);
}
  [(set_attr "type" "multi")
   (set (attr "length")
        (symbol_ref "riscv_amept::raw_memory_length (operands[0])"))])

(define_int_iterator AMEPT_TYPED_LOAD
  [UNSPECV_AMEPT_TYPED_LOAD_I8 UNSPECV_AMEPT_TYPED_LOAD_T_I8])
(define_int_attr amept_tload_name
  [(UNSPECV_AMEPT_TYPED_LOAD_I8 "load_i8")
   (UNSPECV_AMEPT_TYPED_LOAD_T_I8 "load_t_i8")])
(define_int_attr amept_tload_asm
  [(UNSPECV_AMEPT_TYPED_LOAD_I8 "mls.st.e8")
   (UNSPECV_AMEPT_TYPED_LOAD_T_I8 "mls.tst.e8")])

(define_insn "riscv_amept_<amept_tload_name><mode>"
  [(set (match_operand:AMEPTM1 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPTM1
          [(mem:BLK (match_operand:P 1 "register_operand" "r"))
           (match_operand:P 2 "register_operand" "r")] AMEPT_TYPED_LOAD))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "<amept_tload_asm>\t%0,(%1),%2"
  [(set_attr "type" "load") (set_attr "length" "4")])

(define_insn "riscv_amept_zero_i32"
  [(set (match_operand:AMEPTA1 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA1 [(const_int 0)] UNSPECV_AMEPT_TYPED_ZERO))]
  "TARGET_XAMEPTB"
  "mzero\t%0"
  [(set_attr "type" "multi") (set_attr "length" "4")])

(define_insn "riscv_amept_mmacc_acc32"
  [(set (match_operand:AMEPTA1 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA1
          [(match_operand:AMEPTA1 1 "register_operand" "0")
           (match_operand:AMEPTM1 2 "register_operand" "Wam")
           (match_operand:AMEPTM1 3 "register_operand" "Wam")
           (match_operand:SI 4 "const_int_operand" "n")]
          UNSPECV_AMEPT_TYPED_INT_MMACC))]
  "TARGET_XAMEPTB"
{
  return riscv_amept::output_typed_mm (operands);
}
  [(set_attr "type" "multi")
   (set (attr "length") (symbol_ref "riscv_amept::typed_mm_length (operands[4])"))])

(define_insn "riscv_amept_store_i32<mode>"
  [(set (mem:BLK (match_operand:P 0 "register_operand" "r"))
        (unspec_volatile:BLK
          [(match_operand:AMEPTA1 1 "register_operand" "Waa")
           (match_operand:P 2 "register_operand" "r")]
          UNSPECV_AMEPT_TYPED_STORE_I32))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "msa.st.e32\t%1,(%0),%2"
  [(set_attr "type" "store") (set_attr "length" "4")])

(define_mode_iterator AMEPT_FSRC [AMEPTM1 (AMEPTM2 "TARGET_XAMEPTG")])
(define_mode_attr amept_fsrc_name [(AMEPTM1 "bf16") (AMEPTM2 "f32x2")])
(define_mode_attr amept_fsrc_type [(AMEPTM1 "bf16") (AMEPTM2 "fp32")])
(define_mode_attr amept_fsrc_bits [(AMEPTM1 "16") (AMEPTM2 "32")])
(define_int_iterator AMEPT_FLOAD
  [UNSPECV_AMEPT_TYPED_FLOAD UNSPECV_AMEPT_TYPED_FLOAD_T
   UNSPECV_AMEPT_TYPED_FLOAD_P UNSPECV_AMEPT_TYPED_FLOAD_PT])
(define_int_attr amept_fload_name
  [(UNSPECV_AMEPT_TYPED_FLOAD "load") (UNSPECV_AMEPT_TYPED_FLOAD_T "load_t")
   (UNSPECV_AMEPT_TYPED_FLOAD_P "load_partial") (UNSPECV_AMEPT_TYPED_FLOAD_PT "load_t_partial")])
(define_int_attr amept_fload_form
  [(UNSPECV_AMEPT_TYPED_FLOAD "st") (UNSPECV_AMEPT_TYPED_FLOAD_T "tst")
   (UNSPECV_AMEPT_TYPED_FLOAD_P "pst") (UNSPECV_AMEPT_TYPED_FLOAD_PT "ptst")])
(define_int_attr amept_fload_len
  [(UNSPECV_AMEPT_TYPED_FLOAD "4") (UNSPECV_AMEPT_TYPED_FLOAD_T "4")
   (UNSPECV_AMEPT_TYPED_FLOAD_P "8") (UNSPECV_AMEPT_TYPED_FLOAD_PT "8")])

(define_int_iterator AMEPT_ACC_LOAD [UNSPECV_AMEPT_TYPED_FLOAD UNSPECV_AMEPT_TYPED_FLOAD_P])
(define_insn "riscv_amept_<amept_fload_name>_acc32<mode>"
  [(set (match_operand:AMEPTA1 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA1
          [(mem:BLK (match_operand:P 1 "register_operand" "r"))
           (match_operand:P 2 "register_operand" "r")] AMEPT_ACC_LOAD))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mla.<amept_fload_form>.e32\t%0,(%1),%2"
  [(set_attr "type" "load") (set_attr "length" "<amept_fload_len>")])

(define_insn "riscv_amept_<amept_fload_name>_<amept_fsrc_name><P:mode>"
  [(set (match_operand:AMEPT_FSRC 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPT_FSRC
          [(mem:BLK (match_operand:P 1 "register_operand" "r"))
           (match_operand:P 2 "register_operand" "r")] AMEPT_FLOAD))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mls.<amept_fload_form>.e<amept_fsrc_bits>\t%0<amept_group>,(%1),%2"
  [(set_attr "type" "load") (set_attr "length" "<amept_fload_len>")])

(define_insn "riscv_amept_mmacc_<amept_fsrc_name>_f32"
  [(set (match_operand:AMEPTA1 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA1
          [(match_operand:AMEPTA1 1 "register_operand" "0")
           (match_operand:AMEPT_FSRC 2 "register_operand" "Wam")
           (match_operand:AMEPT_FSRC 3 "register_operand" "Wam")
           (reg:SI FRM_REGNUM)] UNSPECV_AMEPT_TYPED_FMMACC))]
  "TARGET_XAMEPTB && TARGET_HARD_FLOAT"
  "mmacc\t%0.fp32,%2<amept_group>.<amept_fsrc_type>,%3<amept_group>.<amept_fsrc_type>"
  [(set_attr "type" "multi") (set_attr "length" "4")])

(define_int_iterator AMEPT_WFULL [UNSPECV_AMEPT_TYPED_FLOAD UNSPECV_AMEPT_TYPED_FLOAD_T])
(define_insn "riscv_amept_fp_tile_mm_<mode>"
  [(set (match_operand:AMEPTA1 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA1
          [(match_operand:AMEPTA1 1 "register_operand" "0")
           (match_operand:AMEPT_FSRC 2 "register_operand" "Wam")
           (match_operand:AMEPT_FSRC 3 "register_operand" "Wam")
           (match_operand:SI 4 "const_int_operand" "n")
           (reg:SI FRM_REGNUM)] UNSPECV_AMEPT_TYPED_FMMACC))]
  "TARGET_XAMEPTB && TARGET_HARD_FLOAT"
{
  return riscv_amept::output_typed_mm (operands);
}
  [(set_attr "type" "multi")
   (set (attr "length") (symbol_ref "riscv_amept::typed_mm_length (operands[4])"))])

(define_insn "riscv_amept_<amept_fload_name>_f64x4<mode>"
  [(set (match_operand:AMEPTM4 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPTM4
          [(mem:BLK (match_operand:P 1 "register_operand" "r"))
           (match_operand:P 2 "register_operand" "r")] AMEPT_WFULL))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTFP64MM"
  "mls.<amept_fload_form>.e64\t%0x4,(%1),%2"
  [(set_attr "type" "load") (set_attr "length" "4")])

(define_insn "riscv_amept_zero_acc64"
  [(set (match_operand:AMEPTA2 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA2 [(const_int 0)] UNSPECV_AMEPT_TYPED_ZERO))]
  "TARGET_XAMEPTI16I64MM || TARGET_XAMEPTFP32FP64MM || TARGET_XAMEPTFP64MM"
{
  operands[1] = gen_rtx_REG (AMEPTA1mode, REGNO (operands[0]) + 1);
  return "mzero\t%0\n\tmzero\t%1";
}
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_int_iterator AMEPT_PACKED_LOAD
  [UNSPECV_AMEPT_TYPED_LOAD_E4 UNSPECV_AMEPT_TYPED_LOAD_T_E4
   UNSPECV_AMEPT_TYPED_LOAD_E2 UNSPECV_AMEPT_TYPED_LOAD_T_E2])
(define_int_attr amept_packed_name
  [(UNSPECV_AMEPT_TYPED_LOAD_E4 "load_e4") (UNSPECV_AMEPT_TYPED_LOAD_T_E4 "load_t_e4")
   (UNSPECV_AMEPT_TYPED_LOAD_E2 "load_e2") (UNSPECV_AMEPT_TYPED_LOAD_T_E2 "load_t_e2")])
(define_int_attr amept_packed_form
  [(UNSPECV_AMEPT_TYPED_LOAD_E4 "st.e4") (UNSPECV_AMEPT_TYPED_LOAD_T_E4 "tst.e4")
   (UNSPECV_AMEPT_TYPED_LOAD_E2 "st.e2") (UNSPECV_AMEPT_TYPED_LOAD_T_E2 "tst.e2")])
(define_insn "riscv_amept_<amept_packed_name><mode>"
  [(set (match_operand:AMEPTM1 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPTM1
          [(mem:BLK (match_operand:P 1 "register_operand" "r"))
           (match_operand:P 2 "register_operand" "r")] AMEPT_PACKED_LOAD))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mls.<amept_packed_form>\t%0,(%1),%2"
  [(set_attr "type" "load") (set_attr "length" "8")])

(define_insn "riscv_amept_mmaccs"
  [(set (match_operand:AMEPTA1 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA1
          [(match_operand:AMEPTA1 1 "register_operand" "0")
           (match_operand:AMEPTM1 2 "register_operand" "Wam")
           (match_operand:AMEPTM1 3 "register_operand" "Wam")
           (match_operand:SI 4 "const_int_operand" "n")
           (match_operand:SI 5 "const_int_operand" "n")
           (match_operand:SI 6 "const_int_operand" "n")
           (reg:AMEPTM1 AMEPT_SC0A_REGNUM)
           (reg:AMEPTM1 AMEPT_SC0B_REGNUM)
           (reg:SI FRM_REGNUM)] UNSPECV_AMEPT_TYPED_MMACCS))]
  "TARGET_XAMEPTXOFP4FP32MM || TARGET_XAMEPTXOFP8FP32MM"
{
  return riscv_amept::output_scaled_mm (operands);
}
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_insn "riscv_amept_load_acc64<mode>"
  [(set (match_operand:AMEPTA2 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA2
          [(mem:BLK (match_operand:P 1 "register_operand" "r"))
           (match_operand:P 2 "register_operand" "r")] UNSPECV_AMEPT_TYPED_FLOAD))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTI16I64MM || TARGET_XAMEPTFP32FP64MM || TARGET_XAMEPTFP64MM"
  "mla.st.e64\t%0,(%1),%2"
  [(set_attr "type" "load") (set_attr "length" "4")])

(define_insn "riscv_amept_store_acc64<mode>"
  [(set (mem:BLK (match_operand:P 0 "register_operand" "r"))
        (unspec_volatile:BLK
          [(match_operand:AMEPTA2 1 "register_operand" "Waa")
           (match_operand:P 2 "register_operand" "r")] UNSPECV_AMEPT_TYPED_STORE_I32))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTI16I64MM || TARGET_XAMEPTFP32FP64MM || TARGET_XAMEPTFP64MM"
  "msa.st.e64\t%1,(%0),%2"
  [(set_attr "type" "store") (set_attr "length" "4")])

(define_insn "riscv_amept_mmacc_int_acc64"
  [(set (match_operand:AMEPTA2 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA2
          [(match_operand:AMEPTA2 1 "register_operand" "0")
           (match_operand:AMEPTM1 2 "register_operand" "Wam")
           (match_operand:AMEPTM1 3 "register_operand" "Wam")
           (match_operand:SI 4 "const_int_operand" "n")] UNSPECV_AMEPT_TYPED_ACC64_MM))]
  "TARGET_XAMEPTI16I64MM"
{
  return riscv_amept::output_typed_mm (operands);
}
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_mode_iterator AMEPT_WFSRC [(AMEPTM2 "TARGET_XAMEPTFP32FP64MM")
                                   (AMEPTM4 "TARGET_XAMEPTFP64MM")])
(define_insn "riscv_amept_mmacc_<mode>_acc64"
  [(set (match_operand:AMEPTA2 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA2
          [(match_operand:AMEPTA2 1 "register_operand" "0")
           (match_operand:AMEPT_WFSRC 2 "register_operand" "Wam")
           (match_operand:AMEPT_WFSRC 3 "register_operand" "Wam")
           (match_operand:SI 4 "const_int_operand" "n")
           (reg:SI FRM_REGNUM)] UNSPECV_AMEPT_TYPED_ACC64_MM))]
  "TARGET_DOUBLE_FLOAT"
{
  return riscv_amept::output_typed_mm (operands);
}
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_int_iterator AMEPT_PARTIAL_LOAD
  [UNSPECV_AMEPT_TYPED_LOAD_PARTIAL_I8 UNSPECV_AMEPT_TYPED_LOAD_T_PARTIAL_I8])
(define_int_attr amept_pload_name
  [(UNSPECV_AMEPT_TYPED_LOAD_PARTIAL_I8 "load_partial_i8")
   (UNSPECV_AMEPT_TYPED_LOAD_T_PARTIAL_I8 "load_t_partial_i8")])
(define_int_attr amept_pload_asm
  [(UNSPECV_AMEPT_TYPED_LOAD_PARTIAL_I8 "mls.pst.e8")
   (UNSPECV_AMEPT_TYPED_LOAD_T_PARTIAL_I8 "mls.ptst.e8")])

(define_insn "riscv_amept_<amept_pload_name><mode>"
  [(set (match_operand:AMEPTM1 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPTM1
          [(mem:BLK (match_operand:P 1 "register_operand" "r"))
           (match_operand:P 2 "register_operand" "r")] AMEPT_PARTIAL_LOAD))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "<amept_pload_asm>\t%0,(%1),%2"
  [(set_attr "type" "load") (set_attr "length" "8")])

(define_insn "riscv_amept_store_partial_i32<mode>"
  [(set (mem:BLK (match_operand:P 0 "register_operand" "r"))
        (unspec_volatile:BLK
          [(match_operand:AMEPTA1 1 "register_operand" "Waa")
           (match_operand:P 2 "register_operand" "r")]
          UNSPECV_AMEPT_TYPED_STORE_PARTIAL_I32))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "msa.pst.e32\t%1,(%0),%2"
  [(set_attr "type" "store") (set_attr "length" "8")])

(define_int_iterator AMEPT_INT_BINARY
  [UNSPECV_AMEPT_TYPED_ADD UNSPECV_AMEPT_TYPED_SUB UNSPECV_AMEPT_TYPED_MUL
   UNSPECV_AMEPT_TYPED_MAX UNSPECV_AMEPT_TYPED_MIN])
(define_int_attr amept_int_op
  [(UNSPECV_AMEPT_TYPED_ADD "add") (UNSPECV_AMEPT_TYPED_SUB "sub")
   (UNSPECV_AMEPT_TYPED_MUL "mul") (UNSPECV_AMEPT_TYPED_MAX "max")
   (UNSPECV_AMEPT_TYPED_MIN "min")])

(define_insn "riscv_amept_<amept_int_op>_<amept_int_name>"
  [(set (match_operand:AMEPT_ONE 0 "register_operand" "=<amept_reg>")
        (unspec_volatile:AMEPT_ONE
          [(match_operand:AMEPT_ONE 1 "register_operand" "<amept_reg>")
           (match_operand:AMEPT_ONE 2 "register_operand" "<amept_reg>")]
          AMEPT_INT_BINARY))]
  "TARGET_XAMEPTB && (<MODE>mode == AMEPTM1mode
    || (TARGET_XAMEPTC && (<AMEPT_INT_BINARY> == UNSPECV_AMEPT_TYPED_ADD
                          || <AMEPT_INT_BINARY> == UNSPECV_AMEPT_TYPED_MUL)))"
  "m<amept_int_op>\t%0.<amept_int_type>,%1.<amept_int_type>,%2.<amept_int_type>"
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_int_iterator AMEPT_INT_UNARY
  [UNSPECV_AMEPT_TYPED_NEG UNSPECV_AMEPT_TYPED_ABS])
(define_int_attr amept_unary_op
  [(UNSPECV_AMEPT_TYPED_NEG "neg") (UNSPECV_AMEPT_TYPED_ABS "abs")])

(define_insn "riscv_amept_<amept_unary_op>_i8"
  [(set (match_operand:AMEPTM1 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPTM1
          [(match_operand:AMEPTM1 1 "register_operand" "Wam")] AMEPT_INT_UNARY))]
  "TARGET_XAMEPTB"
  "m<amept_unary_op>\t%0.int8,%1.int8"
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_int_iterator AMEPT_INT_RED
  [UNSPECV_AMEPT_TYPED_REDMAX_ROW UNSPECV_AMEPT_TYPED_REDMAX_COL
   UNSPECV_AMEPT_TYPED_REDMIN_ROW UNSPECV_AMEPT_TYPED_REDMIN_COL])
(define_int_attr amept_red_name
  [(UNSPECV_AMEPT_TYPED_REDMAX_ROW "redmax_row")
   (UNSPECV_AMEPT_TYPED_REDMAX_COL "redmax_col")
   (UNSPECV_AMEPT_TYPED_REDMIN_ROW "redmin_row")
   (UNSPECV_AMEPT_TYPED_REDMIN_COL "redmin_col")])
(define_int_attr amept_red_asm
  [(UNSPECV_AMEPT_TYPED_REDMAX_ROW "mredmax.row")
   (UNSPECV_AMEPT_TYPED_REDMAX_COL "mredmax.col")
   (UNSPECV_AMEPT_TYPED_REDMIN_ROW "mredmin.row")
   (UNSPECV_AMEPT_TYPED_REDMIN_COL "mredmin.col")])

(define_insn "riscv_amept_<amept_red_name>_i32"
  [(set (match_operand:AMEPTA1 0 "register_operand" "=Waa")
        (unspec_volatile:AMEPTA1
          [(match_operand:AMEPTA1 1 "register_operand" "0")
           (match_operand:AMEPTA1 2 "register_operand" "Waa")] AMEPT_INT_RED))]
  "TARGET_XAMEPTC"
  "<amept_red_asm>\t%0.int32,%2.int32"
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_mode_iterator AMEPT_FP [AMEPTM1 (AMEPTM2 "TARGET_XAMEPTG")
                                (AMEPTA1 "TARGET_XAMEPTC")])
(define_mode_attr amept_ew_len [(AMEPTM1 "8") (AMEPTM2 "16") (AMEPTA1 "8")])

(define_insn "riscv_amept_fp_<amept_int_op>_<mode>"
  [(set (match_operand:AMEPT_FP 0 "register_operand" "=<amept_reg>")
        (unspec_volatile:AMEPT_FP
          [(match_operand:AMEPT_FP 1 "register_operand" "<amept_reg>")
           (match_operand:AMEPT_FP 2 "register_operand" "<amept_reg>")
           (match_operand 3 "const_int_operand" "n")
           (reg:SI FRM_REGNUM)] AMEPT_INT_BINARY))]
  "TARGET_XAMEPTB && TARGET_HARD_FLOAT
   && (<MODE>mode != AMEPTA1mode || <AMEPT_INT_BINARY> == UNSPECV_AMEPT_TYPED_ADD
       || <AMEPT_INT_BINARY> == UNSPECV_AMEPT_TYPED_MUL)"
  "* return riscv_amept::output_typed_fp (operands, \"m<amept_int_op>\", 2);"
  [(set_attr "type" "multi") (set_attr "length" "<amept_ew_len>")])

(define_int_iterator AMEPT_FP_UNARY
  [UNSPECV_AMEPT_TYPED_NEG UNSPECV_AMEPT_TYPED_ABS UNSPECV_AMEPT_TYPED_EXP2
   UNSPECV_AMEPT_TYPED_REC UNSPECV_AMEPT_TYPED_RSQRT])
(define_int_attr amept_fp_unary
  [(UNSPECV_AMEPT_TYPED_NEG "neg") (UNSPECV_AMEPT_TYPED_ABS "abs")
   (UNSPECV_AMEPT_TYPED_EXP2 "exp2") (UNSPECV_AMEPT_TYPED_REC "rec")
   (UNSPECV_AMEPT_TYPED_RSQRT "rsqrt")])

(define_insn "riscv_amept_fp_<amept_fp_unary>_<mode>"
  [(set (match_operand:AMEPT_FSRC 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPT_FSRC
          [(match_operand:AMEPT_FSRC 1 "register_operand" "Wam")
           (match_operand 2 "const_int_operand" "n")] AMEPT_FP_UNARY))]
  "TARGET_XAMEPTB && TARGET_HARD_FLOAT"
  "* return riscv_amept::output_typed_fp (operands, \"m<amept_fp_unary>\", 1);"
  [(set_attr "type" "multi") (set_attr "length" "<amept_ew_len>")])

(define_insn "riscv_amept_fp_fma_<mode>"
  [(set (match_operand:AMEPT_FSRC 0 "register_operand" "=Wam")
        (unspec_volatile:AMEPT_FSRC
          [(match_operand:AMEPT_FSRC 1 "register_operand" "0")
           (match_operand:AMEPT_FSRC 2 "register_operand" "Wam")
           (match_operand:AMEPT_FSRC 3 "register_operand" "Wam")
           (match_operand 4 "const_int_operand" "n")
           (reg:SI FRM_REGNUM)] UNSPECV_AMEPT_TYPED_FMA))]
  "TARGET_XAMEPTB && TARGET_HARD_FLOAT"
  "* return riscv_amept::output_typed_fp (operands, \"mfma\", 3);"
  [(set_attr "type" "multi") (set_attr "length" "<amept_ew_len>")])

(define_insn "riscv_amept_fp_<amept_red_name>_<mode>"
  [(set (match_operand:AMEPT_FP 0 "register_operand" "=<amept_reg>")
        (unspec_volatile:AMEPT_FP
          [(match_operand:AMEPT_FP 1 "register_operand" "0")
           (match_operand:AMEPT_FP 2 "register_operand" "<amept_reg>")
           (match_operand 3 "const_int_operand" "n")] AMEPT_INT_RED))]
  "TARGET_XAMEPTB && TARGET_HARD_FLOAT"
  "* return riscv_amept::output_typed_fp (operands, \"<amept_red_asm>\", 2, true);"
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_mode_iterator AMEPT_CFROM [AMEPTM1 AMEPTA1 (AMEPTM2 "TARGET_XAMEPTG")])
(define_mode_iterator AMEPT_CTO [AMEPTM1 AMEPTA1 (AMEPTM2 "TARGET_XAMEPTG")])
(define_insn "riscv_amept_cvt_<AMEPT_CFROM:mode>_<AMEPT_CTO:mode>"
  [(set (match_operand:AMEPT_CTO 0 "register_operand" "=<AMEPT_CTO:amept_reg>")
        (unspec_volatile:AMEPT_CTO
          [(match_operand:AMEPT_CFROM 1 "register_operand" "<AMEPT_CFROM:amept_reg>")
           (match_operand 2 "const_int_operand" "n")] UNSPECV_AMEPT_TYPED_CVT))]
  "TARGET_XAMEPTB"
  "* return riscv_amept::output_typed_cvt (operands, false);"
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_mode_attr amept_bank [(AMEPTM1 "m") (AMEPTA1 "a")])
(define_mode_iterator AMEPT_FROM [AMEPTM1 AMEPTA1])
(define_insn "riscv_amept_cvt_<AMEPT_FROM:amept_bank>_<AMEPT_ONE:amept_bank>"
  [(set (match_operand:AMEPT_ONE 0 "register_operand" "=<AMEPT_ONE:amept_reg>")
        (unspec_volatile:AMEPT_ONE
          [(match_operand:AMEPT_ONE 1 "register_operand" "0")
           (match_operand:AMEPT_FROM 2 "register_operand" "<AMEPT_FROM:amept_reg>")
           (match_operand 3 "const_int_operand" "n")] UNSPECV_AMEPT_TYPED_CVT_MERGE))]
  "TARGET_XAMEPTB && <AMEPT_ONE:MODE>mode != <AMEPT_FROM:MODE>mode"
  "* return riscv_amept::output_typed_cvt (operands, true);"
  [(set_attr "type" "multi") (set_attr "length" "8")])

(define_int_iterator AMEPT_MSTORE
  [UNSPECV_AMEPT_TYPED_STORE_E2 UNSPECV_AMEPT_TYPED_STORE_E4
   UNSPECV_AMEPT_TYPED_STORE_E16])
(define_int_attr amept_store_bits
  [(UNSPECV_AMEPT_TYPED_STORE_E2 "2") (UNSPECV_AMEPT_TYPED_STORE_E4 "4")
   (UNSPECV_AMEPT_TYPED_STORE_E16 "16")])
(define_int_attr amept_store_len
  [(UNSPECV_AMEPT_TYPED_STORE_E2 "8") (UNSPECV_AMEPT_TYPED_STORE_E4 "8")
   (UNSPECV_AMEPT_TYPED_STORE_E16 "4")])

(define_insn "riscv_amept_store_e<amept_store_bits><mode>"
  [(set (mem:BLK (match_operand:P 0 "register_operand" "r"))
        (unspec_volatile:BLK
          [(match_operand:AMEPTM1 1 "register_operand" "Wam")
           (match_operand:P 2 "register_operand" "r")] AMEPT_MSTORE))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mss.st.e<amept_store_bits>\t%1,(%0),%2"
  [(set_attr "type" "store") (set_attr "length" "<amept_store_len>")])

(define_insn "riscv_amept_store_e32<mode>"
  [(set (mem:BLK (match_operand:P 0 "register_operand" "r"))
        (unspec_volatile:BLK
          [(match_operand:AMEPTM2 1 "register_operand" "Wam")
           (match_operand:P 2 "register_operand" "r")] UNSPECV_AMEPT_TYPED_STORE_E32))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTG"
  "mss.st.e32\t%1x2,(%0),%2"
  [(set_attr "type" "store") (set_attr "length" "4")])

(define_insn "riscv_amept_store_i8<mode>"
  [(set (mem:BLK (match_operand:P 0 "register_operand" "r"))
        (unspec_volatile:BLK
          [(match_operand:AMEPTM1 1 "register_operand" "Wam")
           (match_operand:P 2 "register_operand" "r")]
          UNSPECV_AMEPT_TYPED_STORE_I8))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mss.st.e8\t%1,(%0),%2"
  [(set_attr "type" "store") (set_attr "length" "4")])

(define_insn "riscv_amept_store_partial_i8<mode>"
  [(set (mem:BLK (match_operand:P 0 "register_operand" "r"))
        (unspec_volatile:BLK
          [(match_operand:AMEPTM1 1 "register_operand" "Wam")
           (match_operand:P 2 "register_operand" "r")]
          UNSPECV_AMEPT_TYPED_STORE_PARTIAL_I8))
   (clobber (mem:BLK (scratch)))]
  "TARGET_XAMEPTB"
  "mss.pst.e8\t%1,(%0),%2"
  [(set_attr "type" "store") (set_attr "length" "8")])
