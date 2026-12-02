/* Explicitly typed AME register values.
   Copyright (C) 2026 Free Software Foundation, Inc.
   This file is part of GCC, distributed under GPL version 3 or
   (at your option) any later version.  See COPYING3.  */

#ifndef GCC_RISCV_AMEPT_H
#define GCC_RISCV_AMEPT_H

namespace riscv_amept {

const char *mangle_type (const_tree);

inline unsigned int
m_nregs (machine_mode mode)
{
  switch (mode)
    {
    case E_AMEPTM1mode: return 1;
    case E_AMEPTM2mode: return 2;
    case E_AMEPTM4mode: return 4;
    default: return 0;
    }
}

inline unsigned int
acc_nregs (machine_mode mode)
{
  switch (mode)
    {
    case E_AMEPTA1mode: return 1;
    case E_AMEPTA2mode: return 2;
    default: return 0;
    }
}

inline bool
value_mode_p (machine_mode mode)
{
  return m_nregs (mode) || acc_nregs (mode);
}

} // namespace riscv_amept
#endif
