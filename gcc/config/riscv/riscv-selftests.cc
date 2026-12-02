/* This file is part of GCC.

GCC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3, or (at your option)
any later version.

GCC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#define IN_TARGET_CODE 1

#define INCLUDE_STRING
#define INCLUDE_MAP
#define INCLUDE_VECTOR
#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "tm.h"
#include "rtl.h"
#include "tree.h"
#include "stringpool.h"
#include "function.h"
#include "memmodel.h"
#include "emit-rtl.h"
#include "tm_p.h"
#include "expr.h"
#include "selftest.h"
#include "selftest-rtl.h"
#include "insn-attr.h"
#include "target.h"
#include "optabs.h"
#include "riscv-amept.h"
#include "recog.h"

#if CHECKING_P
using namespace selftest;
class riscv_selftest_arch_abi_setter
{
private:
  std::string m_arch_backup;
  enum riscv_abi_type m_abi_backup;

public:
  riscv_selftest_arch_abi_setter (const char *arch, enum riscv_abi_type abi)
    : m_arch_backup (riscv_arch_str ()), m_abi_backup (riscv_abi)
  {
    riscv_parse_arch_string (arch, &global_options, UNKNOWN_LOCATION);
    riscv_abi = abi;
    riscv_reinit ();
  }
  ~riscv_selftest_arch_abi_setter ()
  {
    riscv_parse_arch_string (m_arch_backup.c_str (), &global_options,
			     UNKNOWN_LOCATION);
    riscv_abi = m_abi_backup;
    riscv_reinit ();
  }
};

static poly_int64
eval_value (rtx x, std::map<unsigned, rtx> &regno_to_rtx)
{
  if (!REG_P (x))
    {
      debug (x);
      gcc_unreachable ();
    }

  rtx expr = NULL_RTX;
  unsigned regno = REGNO (x);
  expr = regno_to_rtx[regno];

  poly_int64 op1_val = 0;
  poly_int64 op2_val = 0;
  if (UNARY_P (expr))
    {
      op1_val = eval_value (XEXP (expr, 0), regno_to_rtx);
    }
  if (BINARY_P (expr))
    {
      op1_val = eval_value (XEXP (expr, 0), regno_to_rtx);
      op2_val = eval_value (XEXP (expr, 1), regno_to_rtx);
    }

  switch (GET_CODE (expr))
    {
    case CONST_POLY_INT:
      return rtx_to_poly_int64 (expr);
    case CONST_INT:
      return INTVAL (expr);

    case MULT:
      if (op1_val.is_constant ())
	return op1_val.to_constant () * op2_val;
      else if (op2_val.is_constant ())
	return op1_val * op2_val.to_constant ();
      else
	gcc_unreachable ();
    case PLUS:
      return op1_val + op2_val;
    default:
      gcc_unreachable ();
    }
}

/* Calculate the value of x register in the sequence.  */
static poly_int64
calculate_x_in_sequence (rtx reg)
{
  std::map<unsigned, rtx> regno_to_rtx;
  rtx_insn *insn;
  for (insn = get_insns (); insn; insn = NEXT_INSN (insn))
    {
      rtx pat = PATTERN (insn);
      rtx dest = SET_DEST (pat);

      if (GET_CODE (pat) == CLOBBER)
	continue;

      if (SUBREG_P (dest))
	continue;

      gcc_assert (REG_P (dest));
      rtx note = find_reg_equal_equiv_note (insn);
      unsigned regno = REGNO (dest);
      if (note)
	regno_to_rtx[regno] = XEXP (note, 0);
      else
	regno_to_rtx[regno] = SET_SRC (pat);
    }

  return eval_value (reg, regno_to_rtx);
}

typedef enum
{
  POLY_TEST_DIMODE,
  POLY_TEST_PMODE
} poly_test_mode_t;

static void
simple_poly_selftest (const char *arch, enum riscv_abi_type abi,
		      const std::vector<machine_mode> &modes)
{
  riscv_selftest_arch_abi_setter rv (arch, abi);
  rtl_dump_test t (SELFTEST_LOCATION, locate_file ("riscv/empty-func.rtl"));
  set_new_first_and_last_insn (NULL, NULL);

  for (machine_mode mode : modes)
    emit_move_insn (gen_reg_rtx (mode),
		    gen_int_mode (BYTES_PER_RISCV_VECTOR, mode));
}

static void
run_poly_int_selftest (const char *arch, enum riscv_abi_type abi,
		       poly_test_mode_t test_mode,
		       const std::vector<poly_int64> &worklist)
{
  riscv_selftest_arch_abi_setter rv (arch, abi);
  rtl_dump_test t (SELFTEST_LOCATION, locate_file ("riscv/empty-func.rtl"));
  set_new_first_and_last_insn (NULL, NULL);
  machine_mode mode = VOIDmode;

  switch (test_mode)
    {
    case POLY_TEST_DIMODE:
      mode = DImode;
      break;
    case POLY_TEST_PMODE:
      mode = Pmode;
      break;
    default:
      gcc_unreachable ();
    }

  for (const poly_int64 &poly_val : worklist)
    {
      start_sequence ();
      rtx dest = gen_reg_rtx (mode);
      emit_move_insn (dest, gen_int_mode (poly_val, mode));
      ASSERT_TRUE (known_eq (calculate_x_in_sequence (dest), poly_val));
      end_sequence ();
    }
}

static void
run_poly_int_selftests (void)
{
  std::vector<poly_int64> worklist
    = {BYTES_PER_RISCV_VECTOR,	    BYTES_PER_RISCV_VECTOR * 8,
       BYTES_PER_RISCV_VECTOR * 32, -BYTES_PER_RISCV_VECTOR * 8,
       -BYTES_PER_RISCV_VECTOR * 32, BYTES_PER_RISCV_VECTOR * 7,
       BYTES_PER_RISCV_VECTOR * 31, -BYTES_PER_RISCV_VECTOR * 7,
       -BYTES_PER_RISCV_VECTOR * 31, BYTES_PER_RISCV_VECTOR * 9,
       BYTES_PER_RISCV_VECTOR * 33, -BYTES_PER_RISCV_VECTOR * 9,
       -BYTES_PER_RISCV_VECTOR * 33, poly_int64 (207, 0),
       poly_int64 (-207, 0),	    poly_int64 (0, 207),
       poly_int64 (0, -207),	    poly_int64 (5555, 0),
       poly_int64 (0, 5555),	    poly_int64 (4096, 4096),
       poly_int64 (17, 4088),	    poly_int64 (3889, 4104),
       poly_int64 (-4096, -4096),   poly_int64 (219, -4088),
       poly_int64 (-4309, -4104),   poly_int64 (-7337, 88),
       poly_int64 (9317, -88),	    poly_int64 (4, 4),
       poly_int64 (17, 4),	    poly_int64 (-7337, 4),
       poly_int64 (-4, -4),	    poly_int64 (-389, -4),
       poly_int64 (4789, -4),	    poly_int64 (-5977, 1508),
       poly_int64 (219, -1508),	    poly_int64 (2, 2),
       poly_int64 (33, 2),	    poly_int64 (-7337, 2),
       poly_int64 (-2, -2),	    poly_int64 (-389, -2),
       poly_int64 (4789, -2),	    poly_int64 (-3567, 954),
       poly_int64 (945, -954),	    poly_int64 (1, 1),
       poly_int64 (977, 1),	    poly_int64 (-339, 1),
       poly_int64 (-1, -1),	    poly_int64 (-12, -1),
       poly_int64 (44, -1),	    poly_int64 (9567, 77),
       poly_int64 (3467, -77)};

  simple_poly_selftest ("rv64imafdv", ABI_LP64D,
			{QImode, HImode, SImode, DImode});
  simple_poly_selftest ("rv32imafdv", ABI_ILP32D, {QImode, HImode, SImode});

  run_poly_int_selftest ("rv64imafdv", ABI_LP64D, POLY_TEST_PMODE, worklist);
  run_poly_int_selftest ("rv64imafd_zve32x1p0", ABI_LP64D, POLY_TEST_PMODE,
			 worklist);
  run_poly_int_selftest ("rv32imafdv", ABI_ILP32, POLY_TEST_PMODE, worklist);
  run_poly_int_selftest ("rv32imafdv", ABI_ILP32, POLY_TEST_DIMODE, worklist);
  run_poly_int_selftest ("rv32imafd_zve32x1p0", ABI_ILP32D, POLY_TEST_PMODE,
			 worklist);
  run_poly_int_selftest ("rv32imafd_zve32x1p0", ABI_ILP32D, POLY_TEST_DIMODE,
			 worklist);
  simple_poly_selftest ("rv64imafdv_zvl256b", ABI_LP64D,
			{QImode, HImode, SImode, DImode});
  simple_poly_selftest ("rv64imafdv_zvl512b", ABI_LP64D,
			{QImode, HImode, SImode, DImode});
  simple_poly_selftest ("rv64imafdv_zvl1024b", ABI_LP64D,
			{QImode, HImode, SImode, DImode});
  simple_poly_selftest ("rv64imafdv_zvl2048b", ABI_LP64D,
			{QImode, HImode, SImode, DImode});
  simple_poly_selftest ("rv64imafdv_zvl4096b", ABI_LP64D,
			{QImode, HImode, SImode, DImode});
}

static void
run_const_vector_selftests (void)
{
  /* We don't need to do the redundant tests in different march && mabi.
     Just pick up the march && mabi which fully support all RVV modes.  */
  riscv_selftest_arch_abi_setter rv ("rv64imafdcv", ABI_LP64D);
  rtl_dump_test t (SELFTEST_LOCATION, locate_file ("riscv/empty-func.rtl"));
  set_new_first_and_last_insn (NULL, NULL);

  machine_mode mode;
  std::vector<HOST_WIDE_INT> worklist = {-111, -17, -16, 7, 15, 16, 111};

  FOR_EACH_MODE_IN_CLASS (mode, MODE_VECTOR_INT)
    {
      if (riscv_vla_mode_p (mode))
	{
	  for (const HOST_WIDE_INT &val : worklist)
	    {
	      start_sequence ();
	      rtx dest = gen_reg_rtx (mode);
	      rtx dup = gen_const_vec_duplicate (mode, GEN_INT (val));
	      emit_move_insn (dest, dup);
	      rtx_insn *insn = get_last_insn ();
	      rtx src = SET_SRC (PATTERN (insn));
	      /* 1.  Should be vmv.v.i for in range of -16 ~ 15.
		 2.  Should be vmv.v.x for exceed -16 ~ 15.  */
	      if (IN_RANGE (val, -16, 15))
		ASSERT_TRUE (
		  rtx_equal_p (XEXP (SET_SRC (PATTERN (insn)), 1), dup));
	      else
		ASSERT_TRUE (GET_CODE (src) == VEC_DUPLICATE);
	      end_sequence ();
	    }
	}
    }

  FOR_EACH_MODE_IN_CLASS (mode, MODE_VECTOR_FLOAT)
    {
      if (riscv_vla_mode_p (mode))
	{
	  scalar_mode inner_mode = GET_MODE_INNER (mode);
	  REAL_VALUE_TYPE f = REAL_VALUE_ATOF ("0.2928932", inner_mode);
	  rtx ele = const_double_from_real_value (f, inner_mode);

	  start_sequence ();
	  rtx dest = gen_reg_rtx (mode);
	  rtx dup = gen_const_vec_duplicate (mode, ele);
	  emit_move_insn (dest, dup);
	  rtx_insn *insn = get_last_insn ();
	  rtx src = SET_SRC (PATTERN (insn));
	  /* Should always be vfmv.v.f.  */
	  ASSERT_TRUE (GET_CODE (src) == VEC_DUPLICATE);
	  end_sequence ();
	}
    }

  FOR_EACH_MODE_IN_CLASS (mode, MODE_VECTOR_BOOL)
    {
      /* Test vmset.m.  */
      if (riscv_vla_mode_p (mode))
	{
	  start_sequence ();
	  rtx dest = gen_reg_rtx (mode);
	  emit_move_insn (dest, CONSTM1_RTX (mode));
	  rtx_insn *insn = get_last_insn ();
	  rtx src = XEXP (SET_SRC (PATTERN (insn)), 1);
	  ASSERT_TRUE (rtx_equal_p (src, CONSTM1_RTX (mode)));
	  end_sequence ();
	}
    }
}

static void
run_broadcast_selftests (void)
{
  /* We don't need to do the redundant tests in different march && mabi.
     Just pick up the march && mabi which fully support all RVV modes.  */
  riscv_selftest_arch_abi_setter rv ("rv64imafdcv", ABI_LP64D);
  rtl_dump_test t (SELFTEST_LOCATION, locate_file ("riscv/empty-func.rtl"));
  set_new_first_and_last_insn (NULL, NULL);

  machine_mode mode;

#define BROADCAST_TEST(MODE_CLASS)                                             \
  FOR_EACH_MODE_IN_CLASS (mode, MODE_VECTOR_INT)                               \
    {                                                                          \
      if (riscv_vla_mode_p (mode))					       \
	{                                                                      \
	  rtx_insn *insn;                                                      \
	  rtx src;                                                             \
	  scalar_mode inner_mode = GET_MODE_INNER (mode);                      \
	  /* Test vlse.v with zero stride.  */                                 \
	  start_sequence ();                                                   \
	  rtx addr = gen_reg_rtx (Pmode);                                      \
	  rtx mem = gen_rtx_MEM (inner_mode, addr);                            \
	  expand_vector_broadcast (mode, mem);                                 \
	  insn = get_last_insn ();                                             \
	  src = SET_SRC (PATTERN (insn));                                      \
	  if (strided_load_broadcast_p ())                                     \
	    {                                                                  \
	      ASSERT_TRUE (MEM_P (XEXP (src, 0)));                             \
	      ASSERT_TRUE (                                                    \
		rtx_equal_p (src,                                              \
			     gen_rtx_VEC_DUPLICATE (mode, XEXP (src, 0))));    \
	    }                                                                  \
	  end_sequence ();                                                     \
	  /* Test vmv.v.x or vfmv.v.f.  */                                     \
	  start_sequence ();                                                   \
	  rtx reg = gen_reg_rtx (inner_mode);                                  \
	  expand_vector_broadcast (mode, reg);                                 \
	  insn = get_last_insn ();                                             \
	  src = SET_SRC (PATTERN (insn));                                      \
	  ASSERT_TRUE (REG_P (XEXP (src, 0)));                                 \
	  ASSERT_TRUE (                                                        \
	    rtx_equal_p (src, gen_rtx_VEC_DUPLICATE (mode, XEXP (src, 0))));   \
	  end_sequence ();                                                     \
	}                                                                      \
    }

  BROADCAST_TEST (MODE_VECTOR_INT)
  BROADCAST_TEST (MODE_VECTOR_FLOAT)
}

static void
test_vectorize_related_mode (machine_mode vec_mode, scalar_mode ele_mode,
			     machine_mode expected)
{
  opt_machine_mode result = riscv_vector::vectorize_related_mode (vec_mode,
								  ele_mode, 0);
  machine_mode result_mode = result.else_void ();
  ASSERT_TRUE (result_mode == expected);
}

static void
run_vectorize_related_mode_vla_selftests (void)
{
  riscv_selftest_arch_abi_setter rv ("rv64imafdcv", ABI_LP64D);
  enum rvv_max_lmul_enum backup_rvv_max_lmul = rvv_max_lmul;
  rvv_max_lmul = RVV_M1;

  test_vectorize_related_mode (RVVM1QImode, SImode, RVVM1SImode);
  test_vectorize_related_mode (RVVM2QImode, SImode, RVVM1SImode);
  test_vectorize_related_mode (RVVM4QImode, SImode, RVVM1SImode);
  test_vectorize_related_mode (RVVM8QImode, SImode, RVVM1SImode);
  test_vectorize_related_mode (RVVM8QImode, DImode, RVVM1DImode);
  test_vectorize_related_mode (RVVM8QImode, QImode, RVVM1QImode);
  test_vectorize_related_mode (RVVM8QImode, HImode, RVVM1HImode);

  rvv_max_lmul = RVV_M2;

  test_vectorize_related_mode (RVVM1QImode, SImode, RVVM2SImode);
  test_vectorize_related_mode (RVVM2QImode, SImode, RVVM2SImode);
  test_vectorize_related_mode (RVVM4QImode, SImode, RVVM2SImode);
  test_vectorize_related_mode (RVVM8QImode, SImode, RVVM2SImode);
  test_vectorize_related_mode (RVVM8QImode, DImode, RVVM2DImode);
  test_vectorize_related_mode (RVVM8QImode, QImode, RVVM2QImode);
  test_vectorize_related_mode (RVVM8QImode, HImode, RVVM2HImode);

  rvv_max_lmul = RVV_M4;

  test_vectorize_related_mode (RVVM1QImode, SImode, RVVM4SImode);
  test_vectorize_related_mode (RVVM2QImode, SImode, RVVM4SImode);
  test_vectorize_related_mode (RVVM4QImode, SImode, RVVM4SImode);
  test_vectorize_related_mode (RVVM8QImode, SImode, RVVM4SImode);
  test_vectorize_related_mode (RVVM8QImode, DImode, RVVM4DImode);
  test_vectorize_related_mode (RVVM8QImode, QImode, RVVM4QImode);
  test_vectorize_related_mode (RVVM8QImode, HImode, RVVM4HImode);

  rvv_max_lmul = RVV_M8;

  test_vectorize_related_mode (RVVM1QImode, SImode, RVVM4SImode);
  test_vectorize_related_mode (RVVM2QImode, SImode, RVVM8SImode);
  test_vectorize_related_mode (RVVM4QImode, SImode, RVVM8SImode);
  test_vectorize_related_mode (RVVM8QImode, SImode, RVVM8SImode);
  test_vectorize_related_mode (RVVM8QImode, DImode, RVVM8DImode);
  test_vectorize_related_mode (RVVM8QImode, QImode, RVVM8QImode);
  test_vectorize_related_mode (RVVM8QImode, HImode, RVVM8HImode);

  rvv_max_lmul = backup_rvv_max_lmul;
}

static void
run_vectorize_related_mode_vls_rv64gcv_selftests ()
{
  enum rvv_vector_bits_enum backup_rvv_vector_bits = rvv_vector_bits;
  rvv_vector_bits = RVV_VECTOR_BITS_SCALABLE;
  riscv_selftest_arch_abi_setter rv ("rv64imafdcv", ABI_LP64D);
  enum rvv_max_lmul_enum backup_rvv_max_lmul = rvv_max_lmul;
  rvv_max_lmul = RVV_M1;

  test_vectorize_related_mode (  V16QImode, QImode,   V16QImode);
  test_vectorize_related_mode (  V16QImode, HImode,    V8HImode);
  test_vectorize_related_mode (  V16QImode, SImode,    V4SImode);
  test_vectorize_related_mode (  V16QImode, DImode,    V2DImode);

  rvv_max_lmul = RVV_M2;

  test_vectorize_related_mode (  V32QImode, QImode,   V32QImode);
  test_vectorize_related_mode (  V32QImode, HImode,   V16HImode);
  test_vectorize_related_mode (  V32QImode, SImode,    V8SImode);
  test_vectorize_related_mode (  V32QImode, DImode,    V4DImode);

  rvv_max_lmul = RVV_M4;

  test_vectorize_related_mode (  V64QImode, QImode,   V64QImode);
  test_vectorize_related_mode (  V64QImode, HImode,   V32HImode);
  test_vectorize_related_mode (  V64QImode, SImode,   V16SImode);
  test_vectorize_related_mode (  V64QImode, DImode,    V8DImode);

  rvv_max_lmul = RVV_M8;

  test_vectorize_related_mode ( V128QImode, QImode,  V128QImode);
  test_vectorize_related_mode ( V128QImode, HImode,   V64HImode);
  test_vectorize_related_mode ( V128QImode, SImode,   V32SImode);
  test_vectorize_related_mode ( V128QImode, DImode,   V16DImode);

  rvv_vector_bits = backup_rvv_vector_bits;
  rvv_max_lmul = backup_rvv_max_lmul;
}

static void
run_vectorize_related_mode_vls_rv32gc_zve32x_zvl256b_selftests ()
{
  enum rvv_vector_bits_enum backup_rvv_vector_bits = rvv_vector_bits;
  rvv_vector_bits = RVV_VECTOR_BITS_SCALABLE;
  riscv_selftest_arch_abi_setter rv ("rv32gc_zve32x_zvl256b", ABI_ILP32D);
  enum rvv_max_lmul_enum backup_rvv_max_lmul = rvv_max_lmul;
  rvv_max_lmul = RVV_M1;

  test_vectorize_related_mode (  V32QImode, QImode,   V32QImode);
  test_vectorize_related_mode (  V32QImode, HImode,   V16HImode);
  test_vectorize_related_mode (  V32QImode, SImode,    V8SImode);
  test_vectorize_related_mode (  V32QImode, DImode,    VOIDmode);

  test_vectorize_related_mode (  V16QImode, QImode,   V16QImode);
  test_vectorize_related_mode (  V16QImode, HImode,   V16HImode);
  test_vectorize_related_mode (  V16QImode, SImode,    V8SImode);
  test_vectorize_related_mode (  V16QImode, DImode,    VOIDmode);

  rvv_max_lmul = RVV_M2;

  test_vectorize_related_mode (  V32QImode, QImode,   V32QImode);
  test_vectorize_related_mode (  V32QImode, HImode,   V32HImode);
  test_vectorize_related_mode (  V32QImode, SImode,   V16SImode);
  test_vectorize_related_mode (  V32QImode, DImode,    VOIDmode);

  rvv_max_lmul = RVV_M4;

  test_vectorize_related_mode ( V128QImode, QImode,  V128QImode);
  test_vectorize_related_mode ( V128QImode, HImode,   V64HImode);
  test_vectorize_related_mode ( V128QImode, SImode,   V32SImode);
  test_vectorize_related_mode ( V128QImode, DImode,    VOIDmode);

  rvv_max_lmul = RVV_M8;

  test_vectorize_related_mode ( V128QImode, QImode,  V128QImode);
  test_vectorize_related_mode ( V128QImode, HImode,  V128HImode);
  test_vectorize_related_mode ( V128QImode, SImode,   V64SImode);
  test_vectorize_related_mode ( V128QImode, DImode,    VOIDmode);

  rvv_vector_bits = backup_rvv_vector_bits;
  rvv_max_lmul = backup_rvv_max_lmul;

}

static void
run_vectorize_related_mode_vls_selftests (void)
{
  run_vectorize_related_mode_vls_rv64gcv_selftests ();
  run_vectorize_related_mode_vls_rv32gc_zve32x_zvl256b_selftests ();
}

static void
run_vectorize_related_mode_selftests (void)
{
  run_vectorize_related_mode_vla_selftests ();
  run_vectorize_related_mode_vls_selftests ();
}

static unsigned HOST_WIDE_INT
amept_eval_rtx (rtx x, std::map<unsigned, unsigned HOST_WIDE_INT> &regs,
		unsigned n, unsigned vscale)
{
  auto eval = [&](rtx y) { return amept_eval_rtx (y, regs, n, vscale); };
  unsigned HOST_WIDE_INT result;
  switch (GET_CODE (x))
    {
    case REG:
      ASSERT_TRUE (regs.find (REGNO (x)) != regs.end ());
      result = regs[REGNO (x)];
      break;
    case CONST_INT:
      return UINTVAL (x);
    case CONST_POLY_INT:
      {
	poly_int64 value = rtx_to_poly_int64 (x);
	ASSERT_EQ (value.coeffs[2], 0);
	return value.coeffs[0] + value.coeffs[1] * vscale;
      }
    case UNSPEC_VOLATILE:
      ASSERT_EQ (XINT (x, 1), UNSPECV_AMEPT_NLENB);
      result = 2 * n;
      break;
    case SUBREG:
      result = eval (SUBREG_REG (x)) >> (SUBREG_BYTE (x).to_constant () * 8);
      break;
    case PLUS: result = eval (XEXP (x, 0)) + eval (XEXP (x, 1)); break;
    case MINUS: result = eval (XEXP (x, 0)) - eval (XEXP (x, 1)); break;
    case MULT: result = eval (XEXP (x, 0)) * eval (XEXP (x, 1)); break;
    case ASHIFT: result = eval (XEXP (x, 0)) << eval (XEXP (x, 1)); break;
    case LSHIFTRT: result = eval (XEXP (x, 0)) >> eval (XEXP (x, 1)); break;
    case IOR: result = eval (XEXP (x, 0)) | eval (XEXP (x, 1)); break;
    case XOR: result = eval (XEXP (x, 0)) ^ eval (XEXP (x, 1)); break;
    case AND: result = eval (XEXP (x, 0)) & eval (XEXP (x, 1)); break;
    case LTU: result = eval (XEXP (x, 0)) < eval (XEXP (x, 1)); break;
    case GTU: result = eval (XEXP (x, 0)) > eval (XEXP (x, 1)); break;
    case LEU: result = eval (XEXP (x, 0)) <= eval (XEXP (x, 1)); break;
    case GEU: result = eval (XEXP (x, 0)) >= eval (XEXP (x, 1)); break;
    case NEG: result = -eval (XEXP (x, 0)); break;
    case ZERO_EXTEND:
    case TRUNCATE: result = eval (XEXP (x, 0)); break;
    case SIGN_EXTEND:
      {
	rtx input = XEXP (x, 0);
	unsigned int bits = GET_MODE_BITSIZE (GET_MODE (input)).to_constant ();
	result = eval (input);
	if (result & (HOST_WIDE_INT_1U << (bits - 1)))
	  result |= HOST_WIDE_INT_M1U << bits;
	break;
      }
    default:
      debug (x);
      gcc_unreachable ();
    }
  unsigned int bits = GET_MODE_BITSIZE (GET_MODE (x)).to_constant ();
  if (GET_MODE (x) != VOIDmode && bits < HOST_BITS_PER_WIDE_INT)
    result &= (HOST_WIDE_INT_1U << bits) - 1;
  return result;
}

static unsigned HOST_WIDE_INT
amept_eval_sequence (rtx dest, unsigned n, unsigned vscale)
{
  std::map<unsigned, unsigned HOST_WIDE_INT> regs;
  for (rtx_insn *insn = get_insns (); insn; insn = NEXT_INSN (insn))
    {
      if (DEBUG_INSN_P (insn) || NOTE_P (insn))
	continue;
      rtx set = PATTERN (insn);
      if (GET_CODE (set) == CLOBBER)
	continue;
      ASSERT_EQ (GET_CODE (set), SET);
      rtx output = SET_DEST (set);
      unsigned HOST_WIDE_INT value = amept_eval_rtx (SET_SRC (set), regs,
						   n, vscale);
      if (SUBREG_P (output))
	{
	  unsigned int regno = REGNO (SUBREG_REG (output));
	  unsigned int shift = SUBREG_BYTE (output).to_constant () * 8;
	  unsigned int bits = GET_MODE_BITSIZE (GET_MODE (output)).to_constant ();
	  unsigned HOST_WIDE_INT mask = (HOST_WIDE_INT_1U << bits) - 1;
	  regs[regno] = (regs[regno] & ~(mask << shift)) | ((value & mask) << shift);
	}
      else
	{
	  ASSERT_TRUE (REG_P (output));
	  regs[REGNO (output)] = value;
	}
    }
  return amept_eval_rtx (dest, regs, n, vscale);
}

static void
check_amept_group_addresses (unsigned n, unsigned group, bool matrix, bool load)
{
  std::map<unsigned, unsigned HOST_WIDE_INT> regs;
  regs[10] = 0x101;
  unsigned int transferred = 0;
  for (rtx_insn *insn = get_insns (); insn; insn = NEXT_INSN (insn))
    {
      rtx set = single_set (insn);
      rtx mem = load ? SET_SRC (set) : SET_DEST (set);
      if (MEM_P (mem))
	{
	  ASSERT_EQ (amept_eval_rtx (XEXP (mem, 0), regs, n, 0),
		     0x101U + transferred * (matrix ? 2U : 4U) * n * n);
	  ASSERT_TRUE (MEM_VOLATILE_P (mem));
	  ++transferred;
	}
      else
	regs[REGNO (SET_DEST (set))]
	  = amept_eval_rtx (SET_SRC (set), regs, n, 0);
    }
  ASSERT_EQ (transferred, group);
  ASSERT_EQ (regs[10], 0x101U);
}

static void
run_amept_move_selftests ()
{
  const machine_mode modes[] = { E_AMEPTM1mode, E_AMEPTM2mode,
    E_AMEPTM4mode, E_AMEPTA1mode, E_AMEPTA2mode };
  for (const char *arch : { "rv32im_xamept0p4", "rv64im_xamept0p4" })
    {
      riscv_selftest_arch_abi_setter rv (arch, arch[2] == '3' ? ABI_ILP32 : ABI_LP64);
      rtl_dump_test t (SELFTEST_LOCATION, locate_file ("riscv/empty-func.rtl"));
      set_new_first_and_last_insn (NULL, NULL);
      for (machine_mode mode : modes)
	{
	  bool matrix = riscv_amept::m_nregs (mode);
	  unsigned int first = matrix ? AMEPT_M_REG_FIRST : AMEPT_ACC_REG_FIRST;
	  rtx dest = gen_rtx_REG (mode, first), src = gen_rtx_REG (mode, first + 4);
	  rtx_insn *copy = emit_move_insn (dest, src);
	  ASSERT_TRUE (recog_memoized (copy) >= 0);
	  ASSERT_EQ (get_attr_length (copy), mode == E_AMEPTA2mode ? 16 : 8);
	  rtx mem = gen_rtx_MEM (mode, gen_rtx_REG (Pmode, 10));
	  MEM_VOLATILE_P (mem) = 1;
	  ASSERT_TRUE (recog_memoized (emit_move_insn (dest, mem)) >= 0);
	  ASSERT_TRUE (recog_memoized (emit_move_insn (mem, dest)) >= 0);
	  unsigned int group = matrix ? riscv_amept::m_nregs (mode)
				     : riscv_amept::acc_nregs (mode);
	  if (group > 1)
	    {
	      for (bool load : { false, true })
		{
		  start_sequence ();
		  rtx operands[] = { load ? dest : mem, load ? mem : dest,
		    gen_rtx_REG (Pmode, 12), gen_rtx_REG (Pmode, 13) };
		  bool saved_reload_completed = reload_completed;
		  reload_completed = true;
		  riscv_amept_split_whole_move (operands);
		  reload_completed = saved_reload_completed;
		  unsigned int transferred = 0;
		  for (rtx_insn *insn = get_insns (); insn; insn = NEXT_INSN (insn))
		    {
		      ASSERT_TRUE (recog_memoized (insn) >= 0);
		      rtx set = single_set (insn);
		      if (MEM_P (load ? SET_SRC (set) : SET_DEST (set)))
			{
			  rtx part = load ? SET_DEST (set) : SET_SRC (set);
			  ASSERT_EQ (REGNO (part), first + transferred++);
			  ASSERT_EQ (GET_MODE (part), matrix ? E_AMEPTM1mode
				     : E_AMEPTA1mode);
			}
		    }
		  ASSERT_EQ (transferred, group);
		  for (unsigned n : { 4U, 8U, 12U, 128U })
		    check_amept_group_addresses (n, group, matrix, load);
		  end_sequence ();
		}
	    }
	}
    }
}

static void
run_amept_size_selftests ()
{
  const poly_int64 values[] = { {32, 0, 32}, {64, 0, 64}, {128, 0, 128},
    {-32, 0, -32}, {17, 0, 97}, {19, 8, 96}, {-99, -7, 33} };
  for (const char *arch : { "rv32im_xamept0p4", "rv64im_xamept0p4",
			  "rv32gcv_xamept0p4", "rv64gcv_xamept0p4" })
    {
      riscv_selftest_arch_abi_setter rv (arch, arch[2] == '3' ? ABI_ILP32 : ABI_LP64);
      rtl_dump_test t (SELFTEST_LOCATION, locate_file ("riscv/empty-func.rtl"));
      set_new_first_and_last_insn (NULL, NULL);
      for (const auto &value : values)
	{
	  if (value.coeffs[1] && !TARGET_VECTOR)
	    continue;
	  for (machine_mode mode : { Pmode, DImode })
	    {
	      start_sequence ();
	      rtx dest = gen_reg_rtx (mode);
	      emit_move_insn (dest, gen_int_mode (value, mode));
	      for (unsigned n : { 4U, 8U, 12U, 128U, 65532U, 262148U })
		for (unsigned vscale : { 1U, 3U, 7U })
		  {
		    unsigned HOST_WIDE_INT expected = value.coeffs[0];
		    expected += value.coeffs[1] * vscale;
		    expected += value.coeffs[2] * ((unsigned HOST_WIDE_INT) n * n / 16 - 1);
		    if (mode == SImode)
		      expected &= 0xffffffffU;
		    ASSERT_EQ (amept_eval_sequence (dest, n, vscale), expected);
		  }
	      end_sequence ();
	    }
	  start_sequence ();
	  rtx dest = gen_rtx_REG (Pmode, 10), tmp = gen_rtx_REG (Pmode, 11);
	  bool saved_reload_completed = reload_completed;
	  reload_completed = true;
	  riscv_legitimize_poly_move (Pmode, dest, tmp, gen_int_mode (value, Pmode));
	  reload_completed = saved_reload_completed;
	  for (rtx_insn *insn = get_insns (); insn; insn = NEXT_INSN (insn))
	    ASSERT_TRUE (recog_memoized (insn) >= 0);
	  for (unsigned n : { 4U, 12U, 128U })
	    {
	      unsigned HOST_WIDE_INT expected = value.coeffs[0];
	      expected += value.coeffs[1] * 3;
	      expected += value.coeffs[2] * (n * n / 16 - 1);
	      if (!TARGET_64BIT)
		expected &= 0xffffffffU;
	      ASSERT_EQ (amept_eval_sequence (dest, n, 3), expected);
	    }
	  end_sequence ();
	}
    }
}

static void
run_amept_frame_selftests ()
{
  const poly_int64 sizes[] = { {32, 0, 32}, {144, 0, 128}, {208, 16, 128} };
  for (const char *arch : { "rv32gcv_xamept0p4", "rv64gcv_xamept0p4" })
    {
      riscv_selftest_arch_abi_setter rv (arch, arch[2] == '3' ? ABI_ILP32 : ABI_LP64);
      rtl_dump_test t (SELFTEST_LOCATION, locate_file ("riscv/empty-func.rtl"));
      set_new_first_and_last_insn (NULL, NULL);
      unsigned HOST_WIDE_INT maximum = (HOST_WIDE_INT_1U << (BITS_PER_WORD - 1)) - 1;
      rtx saved_limit = stack_limit_rtx;
      rtx saved_sp = stack_pointer_rtx;
      stack_pointer_rtx = gen_raw_REG (Pmode, STACK_POINTER_REGNUM);
      bool saved_limit_stack = crtl->limit_stack;
      stack_limit_rtx = gen_rtx_REG (Pmode, 9);
      for (bool limited : { false, true })
	for (const auto &size : sizes)
	  {
	    crtl->limit_stack = limited;
	    start_sequence ();
	    rtx dest = gen_rtx_REG (Pmode, 10), tmp = gen_rtx_REG (Pmode, 11);
	    bool saved_reload = reload_completed;
	    reload_completed = true;
	    riscv_amept_frame_size (dest, tmp, size);
	    reload_completed = saved_reload;
	    for (rtx_insn *insn = get_insns (); insn; insn = NEXT_INSN (insn))
	      {
		if (recog_memoized (insn) < 0)
		  debug (insn);
		ASSERT_TRUE (recog_memoized (insn) >= 0);
	      }
	    for (unsigned n : { 4U, 12U, 128U, 32764U, 32768U, 65536U,
				262148U, 1073741824U, 2147483644U })
	      for (unsigned vscale : { 1U, 7U, 65535U })
		for (unsigned HOST_WIDE_INT sp : { HOST_WIDE_INT_0U,
			HOST_WIDE_INT_UC (287), HOST_WIDE_INT_UC (288), HOST_WIDE_INT_UC (289),
						   maximum })
		  for (unsigned HOST_WIDE_INT limit : { HOST_WIDE_INT_0U,
						      HOST_WIDE_INT_UC (17), sp + 1 })
		    {
		      unsigned HOST_WIDE_INT fixed = size.coeffs[0] - size.coeffs[2]
			+ size.coeffs[1] * vscale;
		      unsigned HOST_WIDE_INT square = (unsigned HOST_WIDE_INT) n * n / 16;
		      bool fits = square <= (maximum - fixed) / size.coeffs[2];
		      unsigned HOST_WIDE_INT expected = fits ? fixed + square * size.coeffs[2] : 0;
		      bool accepted = fits && expected <= sp
			&& (!limited || (limit <= sp && expected <= sp - limit));
		      std::map<unsigned, unsigned HOST_WIDE_INT> regs;
		      regs[STACK_POINTER_REGNUM] = sp;
		      regs[9] = limit;
		      bool trapped = false;
		      for (rtx_insn *insn = get_insns (); insn; insn = NEXT_INSN (insn))
			{
			  rtx pattern = PATTERN (insn);
			  if (GET_CODE (pattern) == UNSPEC_VOLATILE
			      && XINT (pattern, 1) == UNSPECV_BLOCKAGE)
			    continue;
			  if (GET_CODE (pattern) == TRAP_IF)
			    {
			      if (amept_eval_rtx (XEXP (pattern, 0), regs, n, vscale))
				{
				  trapped = true;
				  break;
				}
			    }
			  else
			    {
			      ASSERT_EQ (GET_CODE (pattern), SET);
			      regs[REGNO (SET_DEST (pattern))]
				= amept_eval_rtx (SET_SRC (pattern), regs, n, vscale);
			    }
			}
		      ASSERT_EQ (trapped, !accepted);
		      if (accepted)
			ASSERT_EQ (regs[10], expected);
		    }
	    end_sequence ();
	  }
      stack_limit_rtx = saved_limit;
      stack_pointer_rtx = saved_sp;
      crtl->limit_stack = saved_limit_stack;
    }
}

static void
run_amept_mode_selftests ()
{
  const machine_mode modes[] = { E_AMEPTM1mode, E_AMEPTM2mode,
    E_AMEPTM4mode, E_AMEPTA1mode, E_AMEPTA2mode };
  const unsigned int groups[] = { 1, 2, 4, 1, 2 };
  const unsigned int sizes[] = { 32, 64, 128, 64, 128 };
  const unsigned int dimensions[] = { 4, 8, 12, 16, 128 };
  const char *arches[] = { "rv32im_xamept0p4", "rv64im_xamept0p4",
			  "rv64gcv_xamept0p4" };
  for (unsigned int a = 0; a < ARRAY_SIZE (arches); ++a)
    {
      riscv_selftest_arch_abi_setter arch (arches[a],
					 a == 0 ? ABI_ILP32 : ABI_LP64);
      for (unsigned int i = 0; i < ARRAY_SIZE (modes); ++i)
	{
	  machine_mode mode = modes[i];
	  unsigned int first = i < 3 ? AMEPT_M_REG_FIRST : AMEPT_ACC_REG_FIRST;
	  unsigned int last = i < 3 ? AMEPT_M_REG_LAST : AMEPT_ACC_REG_LAST;
	  reg_class_t rclass = i < 3 ? AMEPT_M_REGS : AMEPT_ACC_REGS;
	  ASSERT_EQ (GET_MODE_CLASS (mode), MODE_OPAQUE);
	  poly_uint64 bytes = GET_MODE_SIZE (mode);
	  ASSERT_KNOWN_EQ (bytes, poly_uint64 (sizes[i], 0, sizes[i]));
	  ASSERT_KNOWN_EQ (riscv_regmode_natural_size (mode) * groups[i], bytes);
	  ASSERT_EQ (targetm.class_max_nregs (rclass, mode), groups[i]);
	  for (unsigned int n : dimensions)
	    ASSERT_EQ (bytes.coeffs[0] + bytes.coeffs[2] * (n * n / 16 - 1),
		       (i < 3 ? 2 : 4) * n * n * groups[i]);
	  for (unsigned int regno = 0; regno < FIRST_PSEUDO_REGISTER; ++regno)
	    {
	      bool valid = regno >= first && regno + groups[i] - 1 <= last
		&& regno % groups[i] == 0;
	      ASSERT_EQ (targetm.hard_regno_mode_ok (regno, mode), valid);
	      if (valid)
		{
		  ASSERT_EQ (targetm.hard_regno_nregs (regno, mode), groups[i]);
		  ASSERT_EQ (REGNO_REG_CLASS (regno), rclass);
		  ASSERT_TRUE (TEST_HARD_REG_BIT (reg_class_contents[rclass], regno));
		  ASSERT_TRUE (call_used_regs[regno]);
		  ASSERT_FALSE (fixed_regs[regno]);
		}
	    }
	  for (machine_mode other : modes)
	    ASSERT_EQ (targetm.modes_tieable_p (mode, other), mode == other);
	  ASSERT_FALSE (targetm.modes_tieable_p (mode, DImode));
	}
      for (unsigned int regno = AMEPT_M_REG_FIRST;
	   regno <= AMEPT_ACC_REG_LAST; ++regno)
	ASSERT_FALSE (targetm.hard_regno_mode_ok (regno, SImode));
    }

  riscv_selftest_arch_abi_setter arch ("rv64gcv", ABI_LP64D);
  for (unsigned int regno = AMEPT_M_REG_FIRST;
       regno <= AMEPT_ACC_REG_LAST; ++regno)
    {
      ASSERT_TRUE (fixed_regs[regno]);
      for (machine_mode mode : modes)
	ASSERT_FALSE (targetm.hard_regno_mode_ok (regno, mode));
    }
  for (poly_uint64 count : { poly_uint64 (4), poly_uint64 (4, 4, 0) })
    {
      tree type = build_vector_type (intQI_type_node, count);
      ASSERT_KNOWN_EQ (TYPE_VECTOR_SUBPARTS (type), count);
    }
  ASSERT_FALSE (valid_vector_subparts_p (poly_uint64 (4, 0, 4)));
}

static void
run_amept_poly_selftests ()
{
  ASSERT_TRUE (maybe_eq (poly_int64 (32, 0, 32), 288));
  ASSERT_FALSE (maybe_eq (poly_int64 (32, 0, 32), 289));
  ASSERT_FALSE (maybe_eq (31, poly_int64 (32, 0, 32)));
  ASSERT_TRUE (maybe_eq (poly_int64 (8, 8, 0), poly_int64 (32, 0, 32)));
  ASSERT_FALSE (maybe_eq (poly_int64 (8, 8, 0), poly_int64 (32, 8, 32)));
  ASSERT_FALSE (maybe_eq (poly_uint64 (32, 0, 32), 289U));

  /* A conservative comparison must never rule out a concrete solution.  */
  for (int c0 = -2; c0 <= 2; ++c0)
    for (int c1 = -2; c1 <= 2; ++c1)
      for (int c2 = -2; c2 <= 2; ++c2)
	for (int d0 = -2; d0 <= 2; ++d0)
	  for (int d1 = -2; d1 <= 2; ++d1)
	    for (int d2 = -2; d2 <= 2; ++d2)
	      {
		poly_int64 a (c0, c1, c2), b (d0, d1, d2);
		ASSERT_EQ (maybe_eq (a, b), maybe_eq (b, a));
		if (!maybe_eq (a, b))
		  for (int x = 0; x <= 4; ++x)
		    for (int y = 0; y <= 4; ++y)
		      ASSERT_NE (c0 + c1 * x + c2 * y,
				 d0 + d1 * x + d2 * y);
	      }
}

namespace selftest {
/* Run all target-specific selftests.  */
void
riscv_run_selftests (void)
{
  run_amept_mode_selftests ();
  run_amept_poly_selftests ();
  run_amept_move_selftests ();
  run_amept_size_selftests ();
  run_amept_frame_selftests ();
  if (!BYTES_PER_RISCV_VECTOR.is_constant ())
    /* We can know POLY value = [4, 4] when BYTES_PER_RISCV_VECTOR
       is !is_constant () since we can use csrr vlenb and scalar shift
       instruction to compute such POLY value and store it into a scalar
       register.  Whereas, we can't know [4, 4] on it is specified as
       FIXED-VLMAX since BYTES_PER_RISCV_VECTOR = 16 for -march=rv64gcv
       and csrr vlenb is 16 which is totally unrelated to any
       compile-time unknown POLY value.

       Since we never need to compute a compile-time unknown POLY value
       when -mrvv-vector-bits=zvl, disable poly
       selftests in such situation.  */
    run_poly_int_selftests ();
  run_const_vector_selftests ();
  run_broadcast_selftests ();
  run_vectorize_related_mode_selftests ();
}
} // namespace selftest
#endif /* #if CHECKING_P */
