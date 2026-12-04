/* 2.2.9.22 cordio trace macros: the level-1 (ERR) arm, after the extended elog line, also
 * emits a compact record through the new rate limiter 0x43d760 (127 call sites in stock):
 *   if ((flags & 1 || flags & 4) && compress_log_rate_allow_43d760())
 *       compress_log_output(0x04000000 | nargs << 22, fmt, fmt, args...);
 * Expands to nothing before 2.2.9.22. */
#ifndef G2_TRACE_COMPACT_H
#define G2_TRACE_COMPACT_H
#include <stdint.h>
#include "g2_fw_version.h"

#if G2_FW_AT_LEAST(2, 2, 9, 22)
extern uint8_t compress_log_rate_allow_43d760(void);
extern uint32_t audio_log_flags(void); /* log-output flag byte getter */
extern uint32_t compress_log_output(uint32_t, const char *, const char *, ...);
#define G2_TRACE_NARGS_(f, a, b, c, n, ...) n
/* number of arguments after the format string (0..3) */
#define G2_TRACE_NARGS(...) G2_TRACE_NARGS_(__VA_ARGS__, 3u, 2u, 1u, 0u, 0u)
#define G2_TRACE_COMPACT_FMT_(fmt, ...) (fmt), (fmt), ##__VA_ARGS__
#define G2_TRACE_COMPACT_L1(...)                                                          \
    do {                                                                                  \
        if (((audio_log_flags() & 1u) != 0u || (audio_log_flags() & 4u) != 0u) &&         \
            compress_log_rate_allow_43d760() != 0u)                                       \
            (void)compress_log_output(0x04000000u | (G2_TRACE_NARGS(__VA_ARGS__) << 22),  \
                                      G2_TRACE_COMPACT_FMT_(__VA_ARGS__));                \
    } while (0)
#else
#define G2_TRACE_COMPACT_L1(...) do { } while (0)
#endif

#endif
