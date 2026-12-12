# Reset status capture

`display_ring_rtc_snapshot.c` is the consolidated C implementation of stock
`am_hal_reset_status_get` at Apollo-main `0x4D3554`. Board initialization calls
it before arming the watchdog. The function captures the live or shadowed
RSTGEN status into the 16-byte reset reason record, including the reserved
byte and status return value.

The cumulative 2.2.6.10 hybrid builder in
`tools/build/build_g2_watchdog_overlay.py` can link its first 96 bytes at the
stock address with the RAM shadow cell bound to `0x200742AC`. This replaces
the stock-backed entry and leaves the other 74 bytes of the stock function
span in place. The remaining stock code is not a source-completeness claim.
