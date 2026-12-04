#include <stdint.h>
#include "g2_fw_version.h"

/* Official Apollo payload ROM 0x78b7bc; the caller copies all 11 bytes. */
const uint8_t audio_settings_right_version_text[11] = G2_FW_VERSION_STR; /* 2.2.7.14: 0x793CFC */

/* Official Apollo payload ROM 0x78c074; the caller copies all 9 bytes. */
const uint8_t audio_settings_version_text[9] = G2_FW_VERSION_STR; /* 2.2.7.14: 0x7945C0 */
