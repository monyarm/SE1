/* Included by every file of this subset, after <math.h>: the functions are built
   under se1m_ names, so they never clash with (or stand in for) the C library's,
   and the inner helpers keep out of the C library's reserved names. */
#ifndef SE1M_NAMES_H
#define SE1M_NAMES_H

/* musl's <features.h> marks the inner helpers hidden; the engine library exports
   what it links (Windows: --export-all-symbols), so their names are prefixed instead */
#define hidden

/* The same results with and without an FMA unit: musl uses fused multiply-adds
   where the compiler says they are fast, which changes the last bits. */
#define SE1M_FAST_FMA 0

#define sin  se1m_sin
#define cos  se1m_cos
#define tan  se1m_tan
#define asin se1m_asin
#define acos se1m_acos
#define atan se1m_atan
#define atan2 se1m_atan2
#define exp  se1m_exp
#define log  se1m_log
#define pow  se1m_pow

/* (their prototypes, for the files that call each other's) */
#include "se1m.h"

#define __sin  se1m_ksin
#define __cos  se1m_kcos
#define __tan  se1m_ktan
#define __rem_pio2 se1m_rem_pio2
#define __rem_pio2_large se1m_rem_pio2_large
#define __math_xflow   se1m_math_xflow
#define __math_uflow   se1m_math_uflow
#define __math_oflow   se1m_math_oflow
#define __math_divzero se1m_math_divzero
#define __math_invalid se1m_math_invalid
#define __exp_data     se1m_exp_data
#define __log_data     se1m_log_data
#define __pow_log_data se1m_pow_log_data

#endif
