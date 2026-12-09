/* Terminal UI state cluster (audio_terminal_ui_state_base) field offsets by firmware version.
 * TUI_OFF(old) takes the 2.2.9.22..2.2.10.10 offset and gives the offset in the build's layout;
 * it is a constant expression, so builds below 2.3.0.24 get the old offset unchanged.
 * 2.3.0.24 (RAM 0x2006fa18, 0x298 bytes): three new fields at +0x0..+0x8 move 0x0..0x1dc up by 0xc;
 * the old 0x1e0..0x1f3 fields are gone and 0x1f4..0x24c move down by 8; the mode/flag bytes are
 * repacked (map below, from the 2.3.0.24 accessors of each field). */
#ifndef TERMINAL_UI_STATE_LAYOUT_H
#define TERMINAL_UI_STATE_LAYOUT_H
#include "g2_fw_version.h"

#define TUI_OFF_230(old)                                                     \
    ((old) <= 0x1dcu ? (old) + 0xcu :                                        \
     ((old) >= 0x1f4u && (old) <= 0x274u) ? (old) - 8u :                     \
     (old) == 0x275u ? 0x26du : (old) == 0x277u ? 0x26eu :                   \
     (old) == 0x278u ? 0x26fu : (old) == 0x279u ? 0x270u :                   \
     (old) == 0x27au ? 0x272u : (old) == 0x27cu ? 0x274u :                   \
     (old) == 0x27du ? 0x275u : (old) == 0x27eu ? 0x276u :                   \
     (old) == 0x27fu ? 0x277u : (old) == 0x280u ? 0x279u :                   \
     (old) == 0x284u ? 0x27cu : (old) == 0x288u ? 0x284u :                   \
     (old) == 0x28cu ? 0x28cu : (old) == 0x294u ? 0x294u : 0xffffu)

#define TUI_OFF(old) ((uint32_t)G2_FW_SINCE(2, 3, 0, 24, TUI_OFF_230(old), (old)))
#define TUI_SIZE G2_FW_SINCE(2, 3, 0, 24, 0x298u, G2_FW_SINCE(2, 2, 9, 22, 0x2a4u, 0x2a0u))
#endif
