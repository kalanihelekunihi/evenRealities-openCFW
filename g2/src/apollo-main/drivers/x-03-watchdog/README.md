# Apollo main watchdog start

`watchdog_start.c` reconstructs the stock 2.2.6.10 watchdog start at
`0x4B29D8`. Board initialization calls it before the pre-scheduler init table
finishes. It stops watchdog instance 0, configures it from the initialized
16-byte RAM record, then starts it unlocked. The three Ambiq HAL calls and the
RAM record remain separate providers.

`tools/build/build_g2_watchdog_overlay.py` builds a bounded hybrid candidate
from the locked 2.2.6.10 baseline. It compiles this C with the license-free
toolchain, links the function at its stock address with explicit HAL and RAM
bindings, replaces only the 32-byte stock function and literal slot, updates
the application CRC, and repacks the OTA container. With `--with-icache`, it
also links the pinned Ambiq HAL `am_hal_cachectrl_icache_enable` C at `0x474EB4`
and replaces its 68-byte stock-backed prefix while leaving the two adjacent
stock bytes intact. With `--with-boot-delay`, it additionally replaces the
12-byte prefix of the 14-byte `am_util_delay_ms` stock routine at `0x4910F4`
with the consolidated C millisecond-to-microsecond wrapper; its stock return
instruction remains adjacent. With `--with-reset-status`, the builder adds
the 96-byte C reset-status capture described in the ring RTC source directory.
With `--with-wdt-config`, it also links the pinned Ambiq HAL C watchdog
configuration function at `0x52A2D8`, replacing 80 stock-backed bytes while
preserving the adjacent four bytes of its stock span.
With `--with-wdt-start`, it links the matching Ambiq HAL C watchdog start
function at `0x52A32C`, binding its clock request to the recovered stock
callee. This replaces 72 bytes of the 94-byte stock span.
With `--with-wdt-stop`, it compiles that pinned C with GNU pure-code placement
and replaces 66 bytes at the halfword-aligned `0x52A38A`, binding the clock
release callee and preserving the remaining 14 bytes of the stock span.
With `--with-wdt-restart`, it also replaces the 20-byte stock watchdog feed
function at `0x52A3DA` with the pure-code Ambiq HAL C body.
These source bodies differ from stock bytes; the rest of
the baseline retains its existing ownership. These candidates are for
simulator comparison and do not establish source completeness or device
behavior.
