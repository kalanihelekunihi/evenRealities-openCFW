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
the application CRC, and repacks the OTA container. The source body is not
byte-identical to stock; the rest of the baseline retains its existing
ownership. The candidate is for simulator comparison and does not establish
source completeness or device behavior.
