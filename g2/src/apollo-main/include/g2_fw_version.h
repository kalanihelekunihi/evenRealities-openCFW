/* SPDX-License-Identifier: MIT */
/* Stock firmware release the Apollo main build reproduces (docs/multi-version.md).
 *
 * G2_FW_VERSION is MAJOR*1000000 + MINOR*10000 + PATCH*100 + BUILD, so 2.2.6.10 is 2020610 and
 * 2.2.10.10 is 2021010. The build passes -DG2_FW_VERSION=<code> when G2_FW_VERSION=<a.b.c.d> is set in
 * the environment (tools/build/sources.py); with nothing set the build is 2.2.6.10, byte-identical to the
 * single-version tree. Version-specific behaviour is selected with G2_FW_AT_LEAST(a, b, c, d).
 *
 * The identity strings below were read from each stock image at the address given (2.2.6.10 first,
 * then 2.2.7.14 and 2.2.8.4; mapped through each version's addrmap.tsv). Stock compiled each
 * translation unit separately, so __TIME__ differs per unit. */
#ifndef G2_FW_VERSION_H
#define G2_FW_VERSION_H

#define G2_FW_CODE(a, b, c, d) ((a) * 1000000L + (b) * 10000L + (c) * 100L + (d))
#ifndef G2_FW_VERSION
#define G2_FW_VERSION G2_FW_CODE(2, 2, 6, 10)
#endif
#define G2_FW_AT_LEAST(a, b, c, d) (G2_FW_VERSION >= G2_FW_CODE(a, b, c, d))
/* Value that changed in release a.b.c.d (log line numbers, layout offsets, ...): constant-folded. */
#define G2_FW_SINCE(a, b, c, d, since, before) (G2_FW_AT_LEAST(a, b, c, d) ? (since) : (before))

/* Stock build workspace: renamed from s200_ap510b_iar_git for 2.2.8.4 (every embedded source path).
 * Source path literals are written G2_STOCK_ROOT "\\dir\\file.c". */
#if G2_FW_AT_LEAST(2, 2, 8, 4)
#define G2_STOCK_ROOT "D:\\01_workspace\\s200_ap510b_iar"
#else
#define G2_STOCK_ROOT "D:\\01_workspace\\s200_ap510b_iar_git"
#endif

#if G2_FW_VERSION == G2_FW_CODE(2, 2, 6, 10)
#define G2_FW_VERSION_STR "2.2.6.10"                                   /* 0x78A088, 0x78B57C, ... */
#define G2_FW_GIT_DESCRIBE "master:v2.2.6.10-0-gb79923a139f5"          /* 0x756930, 0x758598 */
#define G2_FW_BUILD_DATE "Jul  6 2026"                                 /* 0x78A3AC, 0x78B594, 0x78B984 */
#define G2_FW_BUILD_TIME_SENSOR_HUB "21:37:47"                         /* 0x78A3B8 (eat_core_sensor.c) */
#define G2_FW_BUILD_TIME_MAIN_CONFIG "21:37:52"                        /* 0x78B5A0 (main_config.c) */
#define G2_FW_BUILD_TIME_CLI_SYSINFO "21:37:30"                        /* 0x78B990 (prvCommand_system_info.c) */
#elif G2_FW_VERSION == G2_FW_CODE(2, 2, 7, 14)
#define G2_FW_VERSION_STR "2.2.7.14"                                   /* 0x7925A4, 0x793ABC, ... */
#define G2_FW_GIT_DESCRIBE "master:v2.2.7.14-0-g16d553c39e8a"          /* 0x75E690, 0x7602F8 */
#define G2_FW_BUILD_DATE "Jul 28 2026"                                 /* 0x7928C8, 0x793AD4, 0x793EC4 */
#define G2_FW_BUILD_TIME_SENSOR_HUB "18:48:06"                         /* 0x7928D4 */
#define G2_FW_BUILD_TIME_MAIN_CONFIG "18:48:10"                        /* 0x793AE0 */
#define G2_FW_BUILD_TIME_CLI_SYSINFO "18:47:49"                        /* 0x793ED0 */
#elif G2_FW_VERSION == G2_FW_CODE(2, 2, 8, 4)
#define G2_FW_VERSION_STR "2.2.8.4"                                    /* 0x7964A4, 0x7966BC, ... */
#define G2_FW_GIT_DESCRIBE "V2.2.8:v2.2.8.4-0-g43c04a89fe48"           /* 0x76AFC8, 0x76CC48 */
#define G2_FW_BUILD_DATE "Aug  7 2026"                                 /* 0x793DCC, 0x79505C, 0x795434 */
#define G2_FW_BUILD_TIME_SENSOR_HUB "11:38:44"                         /* 0x793DD8 */
#define G2_FW_BUILD_TIME_MAIN_CONFIG "11:38:50"                        /* 0x795068 */
#define G2_FW_BUILD_TIME_CLI_SYSINFO "11:38:25"                        /* 0x795440 */
#else
#error "G2_FW_VERSION names a stock release this tree does not reproduce yet"
#endif

#endif
