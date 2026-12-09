/* Live settings record (settings_get_config, RAM audio_settings_config_live).
 * 2.3.0.24 drops the 4-byte terminal-mode word at +0x1c (SVC_Settings_Init 0x46fe5c clears
 * 0x4c bytes), so every field at +0x1c and above sits 4 bytes lower there: ALS block +0x1c,
 * ALS scale +0x20, ALS-dirty +0x28, device status words +0x30/+0x34/+0x38, calibration
 * word +0x3c, left version +0x40. G2_LIVE_HI takes the 2.2.10.10 offset. */
#ifndef G2_SETTINGS_LIVE_H
#define G2_SETTINGS_LIVE_H
#include "g2_fw_version.h"
#define G2_LIVE_HI(off) G2_FW_SINCE(2, 3, 0, 24, (off) - 4u, (off))
#endif
