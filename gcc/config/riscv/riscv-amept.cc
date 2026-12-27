/* Explicitly typed AME C/C++ values and builtins.
   Copyright (C) 2026 Free Software Foundation, Inc.
   This file is part of GCC, distributed under GPL version 3 or
   (at your option) any later version.  See COPYING3.  */

#define IN_TARGET_CODE 1
#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "backend.h"
#include "tm.h"
#include "rtl.h"
#include "tree.h"
#include "fold-const.h"
#include "target.h"
#include "memmodel.h"
#include "tm_p.h"
#include "langhooks.h"
#include "stringpool.h"
#include "diagnostic-core.h"
#include "expr.h"
#include "explow.h"
#include "emit-rtl.h"
#include "output.h"
#include "optabs.h"
#include "recog.h"
#include "function.h"
#include "gimple.h"
#include "gimple-iterator.h"
#include "tree-pass.h"
#include "context.h"
#include "basic-block.h"
#include "attribs.h"
#include "riscv-amept.h"

namespace riscv_amept {

using insn_t = uint64_t;
static unsigned int
riscv_insn_length (insn_t word)
{
  return (word & 0x7f) == 0x5f ? 8 : 4;
}
#include "riscv-amept-encoding.h"

enum prototype
{
  ACC_ZERO, M_BINARY, M_UNARY, ACC_BINARY,
  FP32_ZERO, BF16_MMACC, FP32X2_MMACC,
  RAW_MM, RAW_CVT, RAW_MEMORY, NUM_PROTOTYPES,
  TILE_ZERO, WIDE_MM, INT_TILE_MM, SCALE_MM, SCALE_MM16, FP_TILE_MM, FP_TILE_MMN,
  FP_SINGLE, FP_PAIR, FP_FMA, CVT, CVT_MERGE,
  /* Keep the memory forms contiguous, with partial transfers last.  */
  TILE_LOAD, TILE_T_LOAD, TILE_P6_LOAD, TILE_STORE, TILE_T_STORE, TILE_P6_STORE,
  PARTIAL_LOAD, PARTIAL_T_LOAD, PARTIAL_P6_LOAD,
  PARTIAL_STORE, PARTIAL_T_STORE, PARTIAL_P6_STORE
};

enum tile_id {
  M_I8, A_I32, M_BF16, A_F32, M_F32X2, M_I16, M_U16, M_TF32X2,
  M_F64X4, A_I64, A_U64, A_F64, M_E2M1, M_E2M3, M_E3M2, M_E4M3,
  M_E5M2, M_E8M0, M_F16, M_U8, A_U32, M_I4, M_U4, M_I2, M_U2, NO_TILE
};

static bool
raw_signature_p (prototype p)
{
  return p >= RAW_MM && p <= RAW_MEMORY;
}

struct builtin_description
{
  const char *name;
  prototype signature;
  insn_code code32, code64;
  tile_id value, lhs, rhs;
};

static const builtin_description descriptions[] = {
#define AMEPT_BUILTIN(NAME, SIG, RV32, RV64) \
  { #NAME, SIG, CODE_FOR_##RV32, CODE_FOR_##RV64, NO_TILE, NO_TILE, NO_TILE },
#define AMEPT_WIDE(NAME, SIG, TYPE, A, B, RV32, RV64) \
  { #NAME, SIG, CODE_FOR_##RV32, CODE_FOR_##RV64, TYPE, A, B },
#define AMEPT_SAME(NAME, SIG, INSN) AMEPT_BUILTIN (NAME, SIG, INSN, INSN)
#include "riscv-amept-typed-builtins.def"
#undef AMEPT_SAME
#undef AMEPT_WIDE
#undef AMEPT_BUILTIN
};

static const struct {
  const char *name, *mangling;
  machine_mode mode;
  unsigned int datatype;
} nominal[] = {
  { "__amept_m_i8_t", "u14__amept_m_i8_t", E_AMEPTM1mode, 4 },
  { "__amept_acc_i32_t", "u17__amept_acc_i32_t", E_AMEPTA1mode, 8 },
  { "__amept_m_bf16_t", "u16__amept_m_bf16_t", E_AMEPTM1mode, 25 },
  { "__amept_acc_f32_t", "u17__amept_acc_f32_t", E_AMEPTA1mode, 28 },
  { "__amept_m_f32x2_t", "u17__amept_m_f32x2_t", E_AMEPTM2mode, 28 },
  { "__amept_m_i16_t", "u15__amept_m_i16_t", E_AMEPTM1mode, 6 },
  { "__amept_m_u16_t", "u15__amept_m_u16_t", E_AMEPTM1mode, 7 },
  { "__amept_m_tf32x2_t", "u18__amept_m_tf32x2_t", E_AMEPTM2mode, 27 },
  { "__amept_m_f64x4_t", "u17__amept_m_f64x4_t", E_AMEPTM4mode, 29 },
  { "__amept_acc_i64_t", "u17__amept_acc_i64_t", E_AMEPTA2mode, 10 },
  { "__amept_acc_u64_t", "u17__amept_acc_u64_t", E_AMEPTA2mode, 11 },
  { "__amept_acc_f64_t", "u17__amept_acc_f64_t", E_AMEPTA2mode, 29 },
  { "__amept_m_e2m1_t", "u16__amept_m_e2m1_t", E_AMEPTM1mode, 16 },
  { "__amept_m_e2m3_t", "u16__amept_m_e2m3_t", E_AMEPTM1mode, 17 },
  { "__amept_m_e3m2_t", "u16__amept_m_e3m2_t", E_AMEPTM1mode, 18 },
  { "__amept_m_e4m3_t", "u16__amept_m_e4m3_t", E_AMEPTM1mode, 19 },
  { "__amept_m_e5m2_t", "u16__amept_m_e5m2_t", E_AMEPTM1mode, 20 },
  { "__amept_m_e8m0_t", "u16__amept_m_e8m0_t", E_AMEPTM1mode, 21 },
  { "__amept_m_f16_t", "u15__amept_m_f16_t", E_AMEPTM1mode, 24 },
  { "__amept_m_u8_t", "u14__amept_m_u8_t", E_AMEPTM1mode, 5 },
  { "__amept_acc_u32_t", "u17__amept_acc_u32_t", E_AMEPTA1mode, 9 },
  { "__amept_m_i4_t", "u14__amept_m_i4_t", E_AMEPTM1mode, 2 },
  { "__amept_m_u4_t", "u14__amept_m_u4_t", E_AMEPTM1mode, 3 },
  { "__amept_m_i2_t", "u14__amept_m_i2_t", E_AMEPTM1mode, 0 },
  { "__amept_m_u2_t", "u14__amept_m_u2_t", E_AMEPTM1mode, 1 }
};
static_assert (ARRAY_SIZE (nominal) == NO_TILE, "missing AMEPT nominal type");
static GTY(()) tree types[ARRAY_SIZE (nominal)];
static GTY(()) tree decls[ARRAY_SIZE (descriptions)];

bool
type_p (const_tree type)
{
  return type && type != error_mark_node && TREE_CODE (type) == OPAQUE_TYPE
    && value_mode_p (TYPE_MODE (type));
}

const char *
mangle_type (const_tree type)
{
  for (unsigned int i = 0; i < ARRAY_SIZE (types); ++i)
    if (types[i] == TYPE_MAIN_VARIANT (type))
      return nominal[i].mangling;
  return NULL;
}

void
init_builtins ()
{
  if (!TARGET_XAMEPTB)
    return;
  for (unsigned int i = 0; i < ARRAY_SIZE (types); ++i)
    {
      tree t = make_node (OPAQUE_TYPE);
      machine_mode mode = nominal[i].mode;
      SET_TYPE_MODE (t, mode);
      TYPE_SIZE (t) = bitsize_int (GET_MODE_BITSIZE (mode));
      TYPE_SIZE_UNIT (t) = size_int (GET_MODE_SIZE (mode));
      TYPE_PRECISION (t) = GET_MODE_BITSIZE (mode).coeffs[0];
      SET_TYPE_ALIGN (t, 128);
      TYPE_USER_ALIGN (t) = 0;
      TYPE_ARTIFICIAL (t) = 1;
      TYPE_INDIVISIBLE_P (t) = 1;
      types[i] = t;
      lang_hooks.types.register_builtin_type (t, nominal[i].name);
    }
  tree m = types[M_I8], acc = types[A_I32];
  tree bf = types[M_BF16], fpacc = types[A_F32], fp2 = types[M_F32X2];
  tree u = unsigned_type_node;
  tree signatures[NUM_PROTOTYPES] = {
    build_function_type_list (acc, NULL_TREE),
    build_function_type_list (m, m, m, NULL_TREE),
    build_function_type_list (m, m, NULL_TREE),
    build_function_type_list (acc, acc, acc, NULL_TREE),
    build_function_type_list (fpacc, NULL_TREE),
    build_function_type_list (fpacc, fpacc, bf, bf, NULL_TREE),
    build_function_type_list (fpacc, fpacc, fp2, fp2, NULL_TREE),
    build_function_type_list (void_type_node, u, u, u, u, u, u, u,
			      u, u, u, u, u, u, NULL_TREE),
    build_function_type_list (void_type_node, u, u, u, u, u, u, u,
			      u, u, u, NULL_TREE),
    build_function_type_list (void_type_node, u, u, u, u, ptr_type_node,
			      long_integer_type_node, NULL_TREE)
  };
  for (unsigned int i = 0; i < ARRAY_SIZE (decls); ++i)
  {
    const builtin_description &desc = descriptions[i];
    tree sig;
    switch (desc.signature)
      {
      case TILE_LOAD: case TILE_T_LOAD: case TILE_P6_LOAD:
	sig = build_function_type_list (types[desc.value], const_ptr_type_node,
					long_integer_type_node, NULL_TREE);
	break;
      case TILE_ZERO:
	sig = build_function_type_list (types[desc.value], NULL_TREE);
	break;
      case FP_SINGLE: case CVT:
	sig = build_function_type_list (types[desc.value], types[desc.lhs],
					NULL_TREE);
	break;
      case FP_PAIR:
	sig = build_function_type_list (types[desc.value], types[desc.value],
					types[desc.lhs], NULL_TREE);
	break;
      case FP_FMA:
	sig = build_function_type_list (types[desc.value], types[desc.value],
					types[desc.lhs], types[desc.lhs], NULL_TREE);
	break;
      case CVT_MERGE:
	sig = build_function_type_list (types[desc.value], types[desc.value],
					types[desc.lhs], u, u, NULL_TREE);
	break;
      case PARTIAL_LOAD: case PARTIAL_T_LOAD: case PARTIAL_P6_LOAD:
	sig = build_function_type_list (types[desc.value], const_ptr_type_node,
					long_integer_type_node, long_unsigned_type_node,
					long_unsigned_type_node, NULL_TREE);
	break;
      case PARTIAL_STORE: case PARTIAL_T_STORE: case PARTIAL_P6_STORE:
	sig = build_function_type_list (void_type_node, ptr_type_node, types[desc.value],
					long_integer_type_node, long_unsigned_type_node,
					long_unsigned_type_node, NULL_TREE);
	break;
      case SCALE_MM: case SCALE_MM16:
	sig = build_function_type_list (fpacc, fpacc, types[desc.lhs],
					types[desc.rhs], types[M_E8M0],
					types[M_E8M0], u, u, NULL_TREE);
	break;
      case INT_TILE_MM: case FP_TILE_MM: case FP_TILE_MMN: case WIDE_MM:
	sig = build_function_type_list (types[desc.value], types[desc.value],
					types[desc.lhs], types[desc.rhs], NULL_TREE);
	break;
      case TILE_STORE: case TILE_T_STORE: case TILE_P6_STORE:
	sig = build_function_type_list (void_type_node, ptr_type_node,
					types[desc.value], long_integer_type_node, NULL_TREE);
	break;
      default:
	sig = signatures[desc.signature];
      }
    for (const char *prefix : { "__builtin_riscv_amept_", "__riscv_amept_" })
      {
	char *name = concat (prefix, desc.name, NULL);
	tree decl = add_builtin_function (name, sig,
	  (i << RISCV_BUILTIN_SHIFT) | RISCV_BUILTIN_AMEPT,
	  BUILT_IN_MD, NULL, NULL);
	TREE_NOTHROW (decl) = 1;
	decls[i] = decl;
	free (name);
      }
  }
}

tree
builtin_decl (unsigned int code)
{
  return code < ARRAY_SIZE (decls) && decls[code] ? decls[code] : error_mark_node;
}

static bool
raw_features (insn_t word)
{
  unsigned int req = amept_requirements (word);
  const bool enabled[] = {
    TARGET_XAMEPTC, TARGET_XAMEPTG, TARGET_XAMEPTN, TARGET_XAMEPTFP64MM,
    TARGET_XAMEPTFP32FP64MM, TARGET_XAMEPTI16I64MM,
    TARGET_XAMEPTXOFP8FP32MM, TARGET_XAMEPTXOFP4FP32MM,
    TARGET_XAMEPTXNOFP8FP32MM, TARGET_XAMEPTXNOFP4FP32MM
  };
  for (unsigned int i = 0; i < ARRAY_SIZE (enabled); ++i)
    if ((req & (1U << i)) && !enabled[i])
      {
	error ("AMEPT operation requires %qs", amept_feature_names[i]);
	return false;
      }
  if ((req & AMEPT_ANY64) && !enabled[3] && !enabled[4] && !enabled[5])
    {
      error ("AMEPT operation requires a 64-bit accumulation extension");
      return false;
    }
  unsigned int fp = amept_fp_requirement (word);
  if ((fp == 2 && !TARGET_DOUBLE_FLOAT) || (fp && !TARGET_HARD_FLOAT))
    {
      error ("AMEPT floating operation requires %qs", fp == 2 ? "d" : "f");
      return false;
    }
  return true;
}

static rtx
expand_raw (prototype signature, tree exp)
{
  unsigned int args[13] = {};
  unsigned int count = signature == RAW_MEMORY ? 4 : call_expr_nargs (exp);
  for (unsigned int i = 0; i < count; ++i)
    {
      tree arg = CALL_EXPR_ARG (exp, i);
      if (!tree_fits_uhwi_p (arg) || tree_to_uhwi (arg) > 127)
	{
	  error ("AMEPT raw argument %u must be an integer constant in [0, 127]",
		 i + 1);
	  return const0_rtx;
	}
      args[i] = tree_to_uhwi (arg);
    }
  insn_t word = 0;
  if (signature == RAW_MM)
    {
      /* form, destination, A, B, Td, Ta, Tb, kc, rm, sat, ss, r1, r2.  */
      const unsigned int limits[] = {3, 31, 31, 31, 31, 31, 31, 7, 7, 1, 1, 3, 3};
      for (unsigned int i = 0; i < ARRAY_SIZE (limits); ++i)
	if (args[i] > limits[i])
	  goto invalid;
      if (args[0] < 2 && (args[10] || args[11] || args[12]))
	goto invalid;
      word = AMEPT_MM_MATCH | ((insn_t) args[0] << 25)
	| ((insn_t) args[1] << 7) | ((insn_t) args[2] << 15)
	| ((insn_t) args[3] << 20) | ((insn_t) args[4] << 39)
	| ((insn_t) args[5] << 48) | ((insn_t) args[6] << 53)
	| ((insn_t) args[7] << 58) | ((insn_t) args[8] << 44)
	| ((insn_t) args[9] << 47) | ((insn_t) args[10] << 63)
	| ((insn_t) args[11] << 37) | ((insn_t) args[12] << 61);
    }
  else if (signature == RAW_CVT)
    {
      /* kind, destination, Td, destination slot/part, source, Ta,
	 source slot/part, kc, rm, sat.  */
      const unsigned int limits[] = {3, 31, 31, 7, 31, 31, 7, 7, 7, 1};
      for (unsigned int i = 0; i < ARRAY_SIZE (limits); ++i)
	if (args[i] > limits[i])
	  goto invalid;
      word = AMEPT_CVT_MATCH | ((insn_t) args[0] << 25)
	| ((insn_t) args[1] << 7) | ((insn_t) args[2] << 39)
	| ((insn_t) args[3] << 61) | ((insn_t) args[4] << 15)
	| ((insn_t) args[5] << 48) | ((insn_t) args[6] << 53)
	| ((insn_t) args[7] << 58) | ((insn_t) args[8] << 44)
	| ((insn_t) args[9] << 47);
    }
  else
    {
      if (args[0] > 15 || args[1] > 31 || args[2] > 6 || args[3] > 2)
	goto invalid;
      /* The published raw API numbers P6 before E8, unlike the wire field.  */
      static const unsigned char es[] = { AMEPT_ES_E2, AMEPT_ES_E4, AMEPT_ES_P6,
	AMEPT_ES_E8, AMEPT_ES_E16, AMEPT_ES_E32, AMEPT_ES_E64 };
      word = AMEPT_PARTIAL_MATCH | ((insn_t) args[0] << 25)
	| ((insn_t) args[1] << 7) | ((insn_t) es[args[2]] << 41)
	| ((insn_t) args[3] << 39);
      if (!amept_valid_partial (word))
	goto invalid;
      if (!raw_features (word))
	return const0_rtx;
      rtx base = force_reg (Pmode, expand_normal (CALL_EXPR_ARG (exp, 4)));
      rtx stride = expand_normal (CALL_EXPR_ARG (exp, 5));
      if (stride != const0_rtx)
	stride = force_reg (Pmode, stride);
      emit_insn (TARGET_64BIT
	? gen_riscv_amept_raw_memorydi (GEN_INT (word), base, stride)
	: gen_riscv_amept_raw_memorysi (GEN_INT (word), base, stride));
      return const0_rtx;
    }
  if (!amept_valid (word))
    goto invalid;
  if (raw_features (word))
    {
      insn_t short_word = amept_shorten_mm (word);
      emit_insn (short_word ? gen_riscv_amept_raw_word32 (GEN_INT (short_word))
			    : gen_riscv_amept_raw_word64 (GEN_INT (word)));
    }
  return const0_rtx;
invalid:
  error ("invalid AMEPT raw operand, datatype, group, or modifier combination");
  return const0_rtx;
}

static void
format_raw_operand (char (&buf)[24], unsigned int reg, unsigned int type,
		    unsigned int kc, unsigned int index, bool acc)
{
  unsigned int bits = amept_type_width (type) << kc;
  char slot[4];
  const char *suffix = "";
  if (acc ? index != 0 : bits < 16)
    {
      snprintf (slot, sizeof (slot), "[%u]", index & 7);
      suffix = slot;
    }
  else if (!acc && bits > 16)
    suffix = bits == 32 ? "x2" : "x4";
  snprintf (buf, sizeof (buf), "%s%u%s.%s", acc ? "acc" : "m", reg,
	    suffix, amept_type_name (type));
}

/* Use mnemonics so GAS records the dependencies of a function-specific
   target even after .option pop.  The raw RTL still fixes the length.  */
const char *
output_raw_word (rtx value, bool short_p)
{
  insn_t word = UINTVAL (value);
  if (short_p)
    word = amept_expand_short (word);
  gcc_checking_assert (amept_valid (word));

  bool cvt = amept_field (word, 12, 7) == 2;
  unsigned int op = amept_field (word, 25, 3);
  unsigned int kc = amept_field (word, 58, 7);
  unsigned int td = amept_field (word, 39, 31);
  unsigned int ta = amept_field (word, 48, 31);
  char d[24], a[24], b[24] = "", scales[32] = "";
  format_raw_operand (d, amept_field (word, 7, 31), td, kc,
		      cvt ? amept_field (word, 61, 7) : 0, !cvt || (op & 2));
  format_raw_operand (a, amept_field (word, 15, 31), ta, kc,
		      cvt ? amept_field (word, 53, 7) : 0, cvt && (op & 1));
  if (!cvt)
    {
      format_raw_operand (b, amept_field (word, 20, 31),
			  amept_field (word, 53, 31), kc, 0, false);
      if (op >= 2)
	{
	  unsigned int pair = amept_field (word, 63, 1);
	  snprintf (scales, sizeof (scales), ",sc%ua[%u],sc%ub[%u]",
		    pair, amept_field (word, 37, 3),
		    pair, amept_field (word, 61, 3));
	}
    }
  static const char *const names[]
    = { "mmacc", "mmaccn", "mmaccs", "mmaccs.b16" };
  static char text[128];
  snprintf (text, sizeof (text), "%s\t%s,%s%s%s%s,%s%s",
	    cvt ? "mcvt" : names[op], d, a, cvt ? "" : ",", b, scales,
	    amept_round_name (amept_field (word, 44, 7), td >= 16 || ta >= 16),
	    amept_field (word, 47, 1) ? ",sat" : "");
  return text;
}

/* The default-K integer and FP32 products use a short form exactly when
   their ordered type triple is in the draft's short multiply table.  */
unsigned int
typed_mm_length (rtx spec)
{
  unsigned int types = UINTVAL (spec) & 0x7fff;
  for (const auto &t : amept_short_types)
    if (types == (unsigned int) (t[2] | (t[0] << 5) | (t[1] << 10)))
      return 4;
  return 8;
}

const char *
output_typed_mm (rtx *operands)
{
  unsigned int types = UINTVAL (operands[4]);
  unsigned int nregs = m_nregs (GET_MODE (operands[2]));
  const char *group = nregs == 4 ? "x4" : nregs == 2 ? "x2" : "";
  static char text[80];
  snprintf (text, sizeof (text), "mmacc%s\t%%0.%s,%%2%s.%s,%%3%s.%s",
	    types & (1U << 15) ? "n" : "",
	    amept_type_name (types & 31), group, amept_type_name ((types >> 5) & 31),
	    group, amept_type_name ((types >> 10) & 31));
  return text;
}

const char *
output_typed_fp (rtx *ops, const char *name, unsigned int nargs, bool reduction)
{
  const char *type = amept_type_name (UINTVAL (ops[nargs + 1]));
  static char text[80];
  bool group = GET_MODE (ops[0]) == AMEPTM2mode;
  if (reduction)
    {
      const char *suffix = group ? "x2" : "";
      snprintf (text, sizeof (text), "%s\t%%0%s.%s,%%2%s.%s",
		name, suffix, type, suffix, type);
      return text;
    }
  if (nargs == 1)
    snprintf (text, sizeof (text), "%s\t%%0.%s,%%1.%s", name, type, type);
  else
    snprintf (text, sizeof (text), "%s\t%%0.%s,%%%u.%s,%%%u.%s",
	      name, type, nargs - 1, type, nargs, type);
  if (!group)
    return text;

  /* Elementwise instructions address one register, not a tile.  Aligned
     pairs are either equal or disjoint, so in-place updates are safe.  */
  rtx high[4];
  for (unsigned int i = 0; i <= nargs; ++i)
    high[i] = gen_rtx_REG (AMEPTM1mode, REGNO (ops[i]) + 1);
  output_asm_insn (text, ops);
  output_asm_insn (text, high);
  return "";
}

const char *
output_typed_cvt (rtx *ops, bool merge)
{
  unsigned int src = merge ? 2 : 1;
  unsigned int fields = UINTVAL (ops[src + 1]);
  unsigned int d = fields & 31, a = (fields >> 5) & 31;
  auto suffix = [] (rtx reg, unsigned int type, unsigned int index,
		    char *buf) {
    if (GET_MODE (reg) == AMEPTM2mode)
      return "x2";
    if (GET_MODE (reg) == AMEPTM4mode)
      return "x4";
    if (index || amept_type_width (type) < 16)
      {
	snprintf (buf, 4, "[%u]", index & 7);
	return (const char *) buf;
      }
    return "";
  };
  char ds[4], as[4];
  static char text[80];
  snprintf (text, sizeof (text), "mcvt\t%%0%s.%s,%%%u%s.%s%s%s",
	    suffix (ops[0], d, (fields >> 10) & 7, ds), amept_type_name (d),
	    src, suffix (ops[src], a, fields >> 13, as), amept_type_name (a),
	    d >= 16 || a >= 16 ? ",rne" : "", d <= 18 ? ",sat" : "");
  return text;
}

const char *
output_scaled_mm (rtx *operands)
{
  unsigned int fields = UINTVAL (operands[4]);
  static char text[96];
  snprintf (text, sizeof (text), "mmaccs%s\t%%0.fp32,%%2.%s,%%3.%s,"
	    "sc0a[%%5],sc0b[%%6]", fields & (1 << 10) ? ".b16" : "",
	    amept_type_name (fields & 31), amept_type_name ((fields >> 5) & 31));
  return text;
}

static const char *
missing_scale_extension (const builtin_description &desc)
{
  if (desc.value == M_E8M0)
    return TARGET_XAMEPTXOFP4FP32MM || TARGET_XAMEPTXOFP8FP32MM
      ? NULL : "xameptxofp4fp32mm or xameptxofp8fp32mm";
  bool fp4 = desc.lhs == M_E2M1;
  if (desc.signature == SCALE_MM16)
    return fp4 ? (TARGET_XAMEPTXNOFP4FP32MM ? NULL : "xameptxnofp4fp32mm")
	       : (TARGET_XAMEPTXNOFP8FP32MM ? NULL : "xameptxnofp8fp32mm");
  return fp4 ? (TARGET_XAMEPTXOFP4FP32MM ? NULL : "xameptxofp4fp32mm")
	     : (TARGET_XAMEPTXOFP8FP32MM ? NULL : "xameptxofp8fp32mm");
}

static rtx
expand_scaled_mm (const builtin_description &desc, tree exp)
{
  unsigned int row[2];
  for (int i = 0; i < 2; ++i)
    {
      tree arg = CALL_EXPR_ARG (exp, 5 + i);
      if (!tree_fits_uhwi_p (arg) || tree_to_uhwi (arg) > 3)
	{
	  error_at (EXPR_LOCATION (exp),
		    "AMEPT scale row index must be a constant in [0, 3]");
	  return gen_reg_rtx (AMEPTA1mode);
	}
      row[i] = tree_to_uhwi (arg);
    }

  /* Capture every input before either fixed scale destination is written.  */
  rtx input[5];
  for (int i = 0; i < 5; ++i)
    input[i] = copy_to_mode_reg (i == 0 ? AMEPTA1mode : AMEPTM1mode,
				 expand_normal (CALL_EXPR_ARG (exp, i)));
  static_assert (AMEPT_SC0A_REGNUM == AMEPT_M_REG_FIRST
		 && AMEPT_SC0B_REGNUM == AMEPT_M_REG_FIRST + 1);
  emit_move_insn (gen_rtx_REG (AMEPTM1mode, AMEPT_SC0A_REGNUM), input[3]);
  emit_move_insn (gen_rtx_REG (AMEPTM1mode, AMEPT_SC0B_REGNUM), input[4]);
  unsigned int fields = nominal[desc.lhs].datatype | nominal[desc.rhs].datatype << 5
    | (desc.signature == SCALE_MM16) << 10;
  rtx result = gen_reg_rtx (AMEPTA1mode);
  emit_insn (gen_riscv_amept_mmaccs (result, input[0], input[1], input[2],
				    GEN_INT (fields), GEN_INT (row[0]), GEN_INT (row[1])));
  return result;
}

static bool
acc_tile_p (tile_id id)
{
  machine_mode mode = nominal[id].mode;
  return mode == E_AMEPTA1mode || mode == E_AMEPTA2mode;
}

static insn_t
memory_fields (const builtin_description &desc, bool store, bool full_tile)
{
  prototype sig = desc.signature;
  bool transpose = sig == TILE_T_LOAD || sig == TILE_T_STORE
    || sig == PARTIAL_T_LOAD || sig == PARTIAL_T_STORE;
  bool packed = sig == TILE_P6_LOAD || sig == TILE_P6_STORE
    || sig == PARTIAL_P6_LOAD || sig == PARTIAL_P6_STORE;
  machine_mode mode = nominal[desc.value].mode;
  unsigned int lg = mode == E_AMEPTM4mode ? 2 : mode == E_AMEPTM2mode ? 1 : 0;
  unsigned int width = amept_type_width (nominal[desc.value].datatype);
  /* Only normal byte-sized or wider transfers have a short full form.  */
  bool partial = sig >= PARTIAL_LOAD && !(full_tile && !packed && width >= 8);
  unsigned int op = store | (transpose << 1) | (acc_tile_p (desc.value) << 2)
    | (partial << 3);
  unsigned int es = packed ? AMEPT_ES_P6 : exact_log2 (width) - 1;
  insn_t word = AMEPT_PARTIAL_MATCH | ((insn_t) op << 25)
    | ((insn_t) lg << 39) | ((insn_t) es << 41);
  gcc_checking_assert (amept_valid_partial (word));
  return word;
}

const char *
output_memory (rtx *operands, bool raw)
{
  static char text[100];
  insn_t word = UINTVAL (operands[raw ? 0 : 3]);
  unsigned int op = amept_field (word, 25, 15);
  unsigned int group = 1U << amept_field (word, 39, 3);
  static const char *const size[] = { "e2", "e4", "e8", "e16", "e32", "e64", "p6" };
  char reg[12];
  if (raw)
    snprintf (reg, sizeof (reg), "%s%u", (op & 4) ? "acc" : "m",
	      amept_field (word, 7, 31));
  const char *tile = raw ? reg : (op & 1) ? "%1" : "%0";
  const char *base = raw || !(op & 1) ? "%1" : "%0";
  snprintf (text, sizeof (text), "%s.%s%s.%s\t%s%s,(%s),%%z2",
	    (op & 4) ? ((op & 1) ? "msa" : "mla") : ((op & 1) ? "mss" : "mls"),
	    (op & 8) ? "p" : "", (op & 2) ? "tst" : "st",
	    size[amept_field (word, 41, 7)], tile,
	    group == 4 ? "x4" : group == 2 ? "x2" : "", base);
  return text;
}

unsigned int
memory_length (rtx value)
{
  insn_t word = UINTVAL (value);
  unsigned int op = amept_field (word, 25, 15);
  unsigned int size = amept_field (word, 41, 7);
  unsigned int group = amept_field (word, 39, 3);
  return (op & 8) || size < AMEPT_ES_E8 || size == AMEPT_ES_P6
    || (!(op & 4) && size == AMEPT_ES_E32 && group != 1)
    || (!(op & 4) && size == AMEPT_ES_E64 && group != 2) ? 8 : 4;
}

static bool
fits_field_p (tree arg, rtx x, unsigned HOST_WIDE_INT limit)
{
  if (CONST_INT_P (x))
    return UINTVAL (x) <= limit;
  return optimize && TYPE_MODE (TREE_TYPE (arg)) == Pmode
    && wi::leu_p (tree_nonzero_bits (arg), limit);
}

static void
check_field (rtx x, unsigned HOST_WIDE_INT limit)
{
  rtx bound = force_reg (Pmode, GEN_INT (limit));
  emit_insn (gen_riscv_amept_stack_check
	     (Pmode, gen_rtx_GTU (VOIDmode, x, bound), x, bound));
}

/* Counts at least as large as the dimension mean full, encoded as zero.
   Compare in bytes for sub-byte elements so the dimension cannot overflow.  */
static rtx
partial_count (rtx value, rtx dimension, int shift)
{
  rtx result = copy_to_mode_reg (Pmode, value);
  rtx compare = result;
  if (shift > 0)
    compare = expand_simple_binop (Pmode, LSHIFTRT, result, GEN_INT (shift),
				   NULL_RTX, 1, OPTAB_DIRECT);
  else if (shift < 0)
    dimension = expand_simple_binop (Pmode, LSHIFTRT, dimension,
				     GEN_INT (-shift), NULL_RTX, 1, OPTAB_DIRECT);
  rtx_code_label *bounded = gen_label_rtx ();
  emit_cmp_and_jump_insns (compare, dimension, LTU, NULL_RTX, Pmode, 1, bounded);
  emit_move_insn (result, const0_rtx);
  emit_label (bounded);
  return result;
}

static rtx
partial_descriptor (tree exp, int first, tile_id id, bool &full_tile)
{
  tree ld = CALL_EXPR_ARG (exp, first);
  tree nr = CALL_EXPR_ARG (exp, first + 1);
  tree nc = CALL_EXPR_ARG (exp, first + 2);
  rtx stride = expand_normal (ld);
  rtx rows = expand_normal (nr);
  rtx cols = expand_normal (nc);
  unsigned HOST_WIDE_INT ld_max = TARGET_64BIT ? 0xffffffffULL : 65535;
  if (!fits_field_p (ld, stride, ld_max))
    {
      stride = force_reg (Pmode, stride);
      check_field (stride, ld_max);
    }

  /* ULONG_MAX covers either CSR, but a sub-byte row can have more
     columns than fit in XLEN.  */
  unsigned int width = amept_type_width (nominal[id].datatype);
  if (optimize && rows == constm1_rtx)
    rows = const0_rtx;
  if (optimize && cols == constm1_rtx && width >= 8)
    cols = const0_rtx;

  /* Two zero counts select the full tile, but LD must still fit.  */
  full_tile = rows == const0_rtx && cols == const0_rtx;
  if (full_tile)
    return stride;

  /* The instruction already clips representable counts, including zero.  */
  unsigned int limit = TARGET_64BIT ? 65535 : 255;
  bool check_rows = !fits_field_p (nr, rows, limit);
  bool check_cols = !fits_field_p (nc, cols, limit);
  rtx n = NULL_RTX;
  if (check_rows || (check_cols && acc_tile_p (id)))
    {
      n = gen_reg_rtx (Pmode);
      emit_insn (TARGET_64BIT ? gen_riscv_amept_rowsdi (n)
			      : gen_riscv_amept_rowssi (n));
    }
  rtx columns = n;
  int shift = 0;
  /* A grouped M uses 16 bits per column in each register.  When the
     tile is square, reuse the row bound instead of reading amenlenb.  */
  bool square = (unsigned int) riscv_amept_row_bits == MIN (width, 16U);
  if (check_cols && !acc_tile_p (id) && !(optimize && check_rows && square))
    {
      columns = gen_reg_rtx (Pmode);
      emit_insn (TARGET_64BIT ? gen_riscv_amept_nlenbdi (columns)
			      : gen_riscv_amept_nlenbsi (columns));
      /* P6 uses 8 bits per column in the register.  */
      shift = 3 - exact_log2 (MIN (width, 16U));
    }
  bool same_count = (optimize && check_rows && check_cols && columns == n
		     && (REG_P (rows) || CONST_INT_P (rows))
		     && rtx_equal_p (rows, cols));
  if (check_rows)
    rows = partial_count (rows, n, 0);
  if (check_cols)
    cols = same_count ? rows : partial_count (cols, columns, shift);

  /* Both fields are unsigned and equally wide.  Check their union before
     shifting either count into the descriptor.  */
  if (check_rows && check_cols && !same_count)
    check_field (expand_simple_binop (Pmode, IOR, rows, cols, NULL_RTX,
				      1, OPTAB_DIRECT), limit);
  else if (check_rows || check_cols)
    check_field (check_rows ? rows : cols, limit);

  rtx high = expand_simple_binop (Pmode, ASHIFT, rows,
				  GEN_INT (TARGET_64BIT ? 32 : 16), NULL_RTX, 1,
				  OPTAB_DIRECT);
  rtx last = expand_simple_binop (Pmode, ASHIFT, cols,
				  GEN_INT (TARGET_64BIT ? 48 : 24), NULL_RTX, 1,
				  OPTAB_DIRECT);
  high = expand_simple_binop (Pmode, IOR, high, last, NULL_RTX, 1, OPTAB_DIRECT);
  return expand_simple_binop (Pmode, IOR, stride, high, NULL_RTX, 1, OPTAB_DIRECT);
}

/* A conversion addresses either a packed M slot or an ACC part.  */
static unsigned int
cvt_count (tile_id id)
{
  if (acc_tile_p (id))
    return 16 / riscv_amept_row_bits;
  return MAX (1U, 16U / amept_type_width (nominal[id].datatype));
}

rtx
expand_builtin (unsigned int code, tree exp, rtx target)
{
  gcc_assert (code < ARRAY_SIZE (decls));
  bool output = TREE_TYPE (exp) != void_type_node;
  const builtin_description &desc = descriptions[code];
  if (raw_signature_p (desc.signature))
    {
      if (!TARGET_XAMEPTB)
	error ("AMEPT raw operations require %<xameptb0p4%>");
      else
	return expand_raw (desc.signature, exp);
      return const0_rtx;
    }
  if (!TARGET_XAMEPTB || !(TARGET_MUL || TARGET_ZMMUL))
    {
      error ("AMEPT typed operations require %<xameptb0p4%> and %<m%> or %<zmmul%>");
      return output ? gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp))) : const0_rtx;
    }
  if ((desc.signature == ACC_BINARY
       || (desc.signature == FP_PAIR && desc.value == A_F32))
      && !TARGET_XAMEPTC)
    {
      error ("AME accumulator arithmetic and reductions require %<xameptc%>");
      return output ? gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp))) : const0_rtx;
    }
  bool fp_op = desc.signature == FP_SINGLE || desc.signature == FP_PAIR
    || desc.signature == FP_FMA;
  bool cvt = desc.signature == CVT || desc.signature == CVT_MERGE;
  if ((desc.signature == FP32X2_MMACC || desc.value == M_TF32X2
       || desc.value == M_F32X2 || (cvt && desc.lhs == M_F32X2))
      && !TARGET_XAMEPTG)
    {
      error ("AMEPT FP32 group operands require %<xameptg%>");
      return output ? gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp))) : const0_rtx;
    }
  if (!TARGET_HARD_FLOAT
      && (fp_op || (cvt && (nominal[desc.value].datatype >= 16
			    || nominal[desc.lhs].datatype >= 16))))
    {
      error ("AMEPT floating operation requires %<f%>");
      return gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp)));
    }
  unsigned int indices = 0;
  if (desc.signature == CVT && riscv_amept_row_bits != 16
      && acc_tile_p (desc.value) != acc_tile_p (desc.lhs))
    {
      error ("AMEPT whole-tile conversion requires full rows; use a part conversion");
      return gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp)));
    }
  if (desc.signature == CVT_MERGE)
    for (int i = 0; i < 2; ++i)
      {
	tree arg = CALL_EXPR_ARG (exp, 2 + i);
	unsigned int count = cvt_count (i ? desc.lhs : desc.value);
	if (!tree_fits_uhwi_p (arg) || tree_to_uhwi (arg) >= count)
	  {
	    error_at (EXPR_LOCATION (exp),
		      "AMEPT conversion index %d must be a constant in [0, %u]",
		      i + 1, count - 1);
	    return gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp)));
	  }
	indices |= tree_to_uhwi (arg) << (10 + 3 * i);
      }
  if ((desc.signature == BF16_MMACC || desc.signature == FP32X2_MMACC)
      && !TARGET_HARD_FLOAT)
    {
      error ("AMEPT floating multiply requires %<f%>");
      return gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp)));
    }
  if (desc.value == M_E8M0 || desc.signature == SCALE_MM
      || desc.signature == SCALE_MM16)
    {
      if (const char *missing = missing_scale_extension (desc))
	{
	  error ("AMEPT operation requires %qs", missing);
	  return output ? gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp))) : const0_rtx;
	}
      if (desc.value != M_E8M0)
	return expand_scaled_mm (desc, exp);
    }
  else if (desc.signature == FP_TILE_MM
	   || desc.signature == FP_TILE_MMN)
    {
      const char *missing = NULL;
      if (desc.signature == FP_TILE_MMN && !TARGET_XAMEPTN)
	missing = "xameptn";
      else if (nominal[desc.lhs].mode == E_AMEPTM2mode && !TARGET_XAMEPTG)
	missing = "xameptg";
      else if (!TARGET_HARD_FLOAT)
	missing = "f";
      if (missing)
	{
	  error ("AMEPT operation requires %qs", missing);
	  return gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp)));
	}
    }
  else if (desc.value == M_F64X4 || desc.signature == WIDE_MM
	   || (desc.value != NO_TILE && nominal[desc.value].mode == E_AMEPTA2mode))
    {
      const char *missing = NULL;
      if (desc.value == M_F64X4 || desc.lhs == M_F64X4)
	{
	  if (!TARGET_XAMEPTFP64MM)
	    missing = "xameptfp64mm";
	}
      else if (desc.signature == WIDE_MM)
	{
	  tile_id input = desc.lhs;
	  if ((input == M_I16 || input == M_U16) && !TARGET_XAMEPTI16I64MM)
	    missing = "xamepti16i64mm";
	  else if ((input == M_TF32X2 || input == M_F32X2)
		   && !TARGET_XAMEPTFP32FP64MM)
	    missing = "xameptfp32fp64mm";
	}
      else if (!TARGET_XAMEPTI16I64MM && !TARGET_XAMEPTFP32FP64MM
	       && !TARGET_XAMEPTFP64MM)
	missing = "a 64-bit accumulation extension";
      if (missing)
	{
	  error ("AMEPT operation requires %qs", missing);
	  return output ? gen_reg_rtx (TYPE_MODE (TREE_TYPE (exp))) : const0_rtx;
	}
    }
  expand_operand ops[5];
  unsigned int nops = 0;
  if (output)
    create_output_operand (&ops[nops++], target, TYPE_MODE (TREE_TYPE (exp)));
  insn_code icode = TARGET_64BIT ? desc.code64 : desc.code32;
  int nargs = desc.signature == CVT_MERGE ? 2 : call_expr_nargs (exp);
  int first = 0;
  if (desc.signature == CVT_MERGE && cvt_count (desc.value) == 1)
    {
      /* A single slot or part overwrites the entire destination.  Keep
	 the source index and evaluate the old value for side effects only.  */
      expand_expr (CALL_EXPR_ARG (exp, 0), const0_rtx, VOIDmode, EXPAND_NORMAL);
      icode = code_for_riscv_amept_cvt (nominal[desc.lhs].mode,
					nominal[desc.value].mode);
      first = 1;
    }
  bool full_tile = false;
  for (int i = first; i < nargs; ++i)
    {
      if (desc.signature >= PARTIAL_LOAD && i == nargs - 3)
	{
	  rtx descriptor = partial_descriptor (exp, i, desc.value, full_tile);
	  create_input_operand (&ops[nops++], descriptor, Pmode);
	  break;
	}
      tree arg = CALL_EXPR_ARG (exp, i);
      create_input_operand (&ops[nops++], expand_normal (arg), TYPE_MODE (TREE_TYPE (arg)));
    }
  if (fp_op)
    create_integer_operand (&ops[nops++], nominal[desc.value].datatype);
  if (cvt)
    create_integer_operand (&ops[nops++], nominal[desc.value].datatype
			    | (nominal[desc.lhs].datatype << 5) | indices);
  if (desc.signature == WIDE_MM || desc.signature == INT_TILE_MM
      || desc.signature == FP_TILE_MM || desc.signature == FP_TILE_MMN)
    create_integer_operand (&ops[nops++], nominal[desc.value].datatype
			    | (nominal[desc.lhs].datatype << 5)
			    | (nominal[desc.rhs].datatype << 10)
			    | ((desc.signature == FP_TILE_MMN) << 15));
  if (desc.signature >= TILE_LOAD)
    {
      machine_mode mode = nominal[desc.value].mode;
      icode = output ? code_for_riscv_amept_tile_load (mode, Pmode)
		     : code_for_riscv_amept_tile_store (mode, Pmode);
      create_integer_operand (&ops[nops++], memory_fields (desc, !output, full_tile));
    }
  if (!maybe_expand_insn (icode, nops, ops))
    error ("invalid argument to AMEPT typed operation");
  return output ? ops[0].value : const0_rtx;
}

bool
verify_type_context (location_t loc, type_context_kind context, const_tree type,
		     bool silent)
{
  const_tree subject = omp_type_context (context) ? strip_pointer_types (type) : type;
  if (!type_p (subject))
    return true;
  if (!silent)
    error_at (loc, "AMEPT sizeless type %qT is not permitted in this context", type);
  return false;
}

namespace {
const pass_data check_data = {
  GIMPLE_PASS, "ameptcheck", OPTGROUP_NONE, TV_NONE, PROP_cfg, 0, 0, 0, 0
};

class pass_check : public gimple_opt_pass
{
public:
  pass_check (gcc::context *ctxt) : gimple_opt_pass (check_data, ctxt) {}
  opt_pass *clone () override { return new pass_check (m_ctxt); }

  unsigned int execute (function *fun) override
  {
    bool used = type_p (TREE_TYPE (TREE_TYPE (fun->decl)));
    if (used)
      error_at (DECL_SOURCE_LOCATION (fun->decl), "AMEPT typed function returns are not supported");
    for (tree arg = DECL_ARGUMENTS (fun->decl); arg; arg = DECL_CHAIN (arg))
      if (type_p (TREE_TYPE (arg)))
	{
	  used = true;
	  error_at (DECL_SOURCE_LOCATION (arg), "AMEPT typed function parameters are not supported");
	}
    tree local;
    unsigned int i;
    FOR_EACH_LOCAL_DECL (fun, i, local)
      used |= type_p (TREE_TYPE (local));
    location_t raw_loc = UNKNOWN_LOCATION;
    bool handlers = false;
    basic_block bb;
    FOR_EACH_BB_FN (bb, fun)
      {
	edge e;
	edge_iterator ei;
	FOR_EACH_EDGE (e, ei, bb->succs)
	  handlers |= (e->flags & EDGE_EH) != 0;
	for (gimple_stmt_iterator gsi = gsi_start_bb (bb); !gsi_end_p (gsi); gsi_next (&gsi))
	  {
	    gimple *stmt = gsi_stmt (gsi);
	    for (unsigned int j = 0; j < gimple_num_ops (stmt); ++j)
	      {
		tree op = gimple_op (stmt, j);
		used |= op && type_p (TREE_TYPE (op));
	      }
	    if (gcall *call = dyn_cast<gcall *> (stmt))
	      {
		tree decl = gimple_call_fndecl (call);
		bool intrinsic = decl && fndecl_built_in_p (decl, BUILT_IN_MD)
		  && ((DECL_MD_FUNCTION_CODE (decl) & RISCV_BUILTIN_CLASS) == RISCV_BUILTIN_AMEPT);
		used |= intrinsic && !raw_signature_p (descriptions[DECL_MD_FUNCTION_CODE (decl)
						  >> RISCV_BUILTIN_SHIFT].signature);
		if (!intrinsic)
		  {
		    bool typed_call = type_p (gimple_call_return_type (call));
		    for (unsigned int j = 0; j < gimple_call_num_args (call); ++j)
		      typed_call |= type_p (TREE_TYPE (gimple_call_arg (call, j)));
		    if (typed_call)
		      error_at (gimple_location (stmt), "AMEPT typed arguments and returns are not supported for ordinary calls");
		  }
		if (decl && fndecl_built_in_p (decl, BUILT_IN_MD) && DECL_NAME (decl))
		  {
		    const char *name = IDENTIFIER_POINTER (DECL_NAME (decl));
		    if (strstr (name, "_amept_raw_") && !strstr (name, "_raw_fence"))
		      raw_loc = gimple_location (stmt);
		  }
	      }
	  }
      }
    if (!used)
      return 0;
    if (!TARGET_XAMEPTB || !(TARGET_MUL || TARGET_ZMMUL))
      error_at (DECL_SOURCE_LOCATION (fun->decl),
		"AMEPT typed values require %<xameptb0p4%> and %<m%> or %<zmmul%>");
    if (raw_loc != UNKNOWN_LOCATION)
      error_at (raw_loc, "raw register operations and AMEPT typed values cannot be mixed in one function");
    if (handlers || flag_non_call_exceptions)
      error_at (DECL_SOURCE_LOCATION (fun->decl), "AMEPT typed values with local exception handlers are not yet supported");
    if (lookup_attribute ("naked", DECL_ATTRIBUTES (fun->decl))
	|| lookup_attribute ("interrupt", TYPE_ATTRIBUTES (TREE_TYPE (fun->decl))))
      error_at (DECL_SOURCE_LOCATION (fun->decl), "AMEPT typed values are not supported in naked or interrupt functions");
    return 0;
  }
};
} // namespace
} // namespace riscv_amept

gimple_opt_pass *
make_pass_amept_check (gcc::context *ctxt)
{
  return new riscv_amept::pass_check (ctxt);
}

using riscv_amept::types;
using riscv_amept::nominal;
using riscv_amept::decls;
using riscv_amept::descriptions;
#include "gt-riscv-amept.h"
