;; Experimental Zl draft 65c377a.
;; Copyright (C) 2026 Free Software Foundation, Inc.
;; This file is part of GCC, distributed under GPL version 3 or
;; (at your option) any later version.  See COPYING3.

(define_mode_iterator ZLINT [QI HI SI (DI "TARGET_64BIT")])

(define_insn "*riscv_zl_symbol<mode>"
  [(set (match_operand:P 0 "register_operand" "=r")
        (match_operand:P 1 "riscv_zl_symbol_operand" "s"))]
  "TARGET_XZL"
{
  return riscv_cmodel == CM_MEDLOW ? "l.li\t%0,%1" : "l.aipc\t%0,%1";
}
  [(set_attr "type" "arith")
   (set_attr "mode" "<MODE>")
   (set_attr "length" "6")])

(define_insn "*riscv_zl_load<mode>"
  [(set (match_operand:ZLINT 0 "register_operand" "=r")
        (match_operand:ZLINT 1 "riscv_zl_memory_operand" "m"))]
  "TARGET_XZL"
  "l.<load>\t%0,%1"
  [(set_attr "type" "load")
   (set_attr "mode" "<MODE>")
   (set_attr "length" "6")])

(define_insn "*riscv_zl_store<mode>"
  [(set (match_operand:ZLINT 0 "riscv_zl_memory_operand" "=m")
        (match_operand:ZLINT 1 "reg_or_0_operand" "rJ"))]
  "TARGET_XZL"
  "l.<store>\t%z1,%0"
  [(set_attr "type" "store")
   (set_attr "mode" "<MODE>")
   (set_attr "length" "6")])

(define_insn "*riscv_zl_<su>ext<SHORT:mode><GPR:mode>"
  [(set (match_operand:GPR 0 "register_operand" "=r")
        (any_extend:GPR
          (match_operand:SHORT 1 "riscv_zl_memory_operand" "m")))]
  "TARGET_XZL"
  "l.<SHORT:load><u>\t%0,%1"
  [(set_attr "type" "load")
   (set_attr "mode" "<SHORT:MODE>")
   (set_attr "length" "6")])

(define_insn "*riscv_zl_<su>extsidi"
  [(set (match_operand:DI 0 "register_operand" "=r")
        (any_extend:DI
          (match_operand:SI 1 "riscv_zl_memory_operand" "m")))]
  "TARGET_XZL && TARGET_64BIT"
  "l.lw<u>\t%0,%1"
  [(set_attr "type" "load")
   (set_attr "mode" "SI")
   (set_attr "length" "6")])

(define_insn "*riscv_zl_branch<mode>"
  [(set (pc)
        (if_then_else
          (match_operator 1 "ordered_comparison_operator"
            [(match_operand:X 2 "register_operand" "r")
             (match_operand:X 3 "reg_or_0_operand" "rJ")])
          (label_ref (match_operand 0 "" ""))
          (pc)))]
  "TARGET_XZL && !TARGET_XCVBI && !flag_pic"
{
  if (get_attr_length (insn) == 12)
    return "b%r1\t%2,%z3,1f; jump\t%l0,ra; 1:";
  if (get_attr_length (insn) != 6)
    return "b%C1\t%2,%z3,%l0";
  switch (GET_CODE (operands[1]))
    {
    case GT: return "l.blt\t%z3,%2,%l0";
    case GTU: return "l.bltu\t%z3,%2,%l0";
    case LE: return "l.bge\t%z3,%2,%l0";
    case LEU: return "l.bgeu\t%z3,%2,%l0";
    default: return "l.b%C1\t%2,%z3,%l0";
    }
}
  [(set_attr "type" "branch")
   (set_attr "mode" "none")
   (set (attr "length")
        (cond [(and (le (minus (match_dup 0) (pc)) (const_int 4088))
                    (le (minus (pc) (match_dup 0)) (const_int 4092)))
               (const_int 4)
               (and (le (minus (match_dup 0) (pc)) (const_int 1048568))
                    (le (minus (pc) (match_dup 0)) (const_int 1048572)))
               (const_int 6)]
              (const_int 12)))])

(define_insn "*riscv_zl_li<mode>"
  [(set (match_operand:GPR 0 "register_operand" "=r")
        (match_operand:GPR 1 "riscv_zl_const_operand" "i"))]
  "TARGET_XZL"
  {
    HOST_WIDE_INT value = INTVAL (operands[1]);
    if (sext_hwi (value, 32) == value)
      return "l.li\t%0,%1";
    if (sext_hwi (value, 46) == value)
      return "l.li64\t%0,%1";
    rtx parts[3] = {operands[0], GEN_INT (sext_hwi (value, 32)),
                   GEN_INT ((unsigned HOST_WIDE_INT) value >> 32)};
    output_asm_insn ("l.li\t%0,%1; l.lui\t%0,%2", parts);
    return "";
  }
  [(set_attr "type" "arith")
   (set_attr "mode" "<MODE>")
   (set (attr "length")
        (if_then_else (match_test "sext_hwi (INTVAL (operands[1]), 32)
                                  == INTVAL (operands[1])")
                      (const_int 6)
                      (if_then_else
                        (match_test "sext_hwi (INTVAL (operands[1]), 46)
                                     == INTVAL (operands[1])")
                        (const_int 8) (const_int 12))))])

(define_insn "*riscv_zl_add<mode>3"
  [(set (match_operand:X 0 "register_operand" "=r")
        (plus:X (match_operand:X 1 "register_operand" "r")
                (match_operand:X 2 "riscv_zl_arith_operand" "i")))]
  "TARGET_XZL"
  "l.addi\t%0,%1,%2"
  [(set_attr "type" "arith")
   (set_attr "mode" "<MODE>")
   (set_attr "length" "6")])

(define_insn "*riscv_zl_<optab><mode>3"
  [(set (match_operand:X 0 "register_operand" "=r")
        (any_bitwise:X (match_operand:X 1 "register_operand" "r")
                       (match_operand:X 2 "riscv_zl_arith_operand" "i")))]
  "TARGET_XZL"
  "l.<insn>i\t%0,%1,%2"
  [(set_attr "type" "logical")
   (set_attr "mode" "<MODE>")
   (set_attr "length" "6")])
