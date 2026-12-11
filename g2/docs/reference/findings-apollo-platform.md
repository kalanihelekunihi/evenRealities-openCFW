# G2 Apollo platform findings (main + bootloader)

Distilled on 2026-10-21 from the Apollo platform experiment directories under `g2/analysis/` (Ambiq HAL, MSPI/IOM/GPIO, FreeRTOS/WSF, Cordio, logging, FlashDB/FAL, TLSF, IAR runtime/startup, bootloader completion), which were removed during consolidation.
Only durable facts are kept: roles, stock addresses, layouts, register behaviour, lineage evidence, stock quirks and open blockers. Process narrative, test counts and intermediate hashes were dropped.
Recover any cited original with `git show pre-consolidation:<path>` (for example `git show pre-consolidation:g2/analysis/ambiq-gpio-config-2026-10-05/REPORT.md`).
Read this alongside [libraries.md](libraries.md), [toolchains.md](toolchains.md) and [memory-map.md](memory-map.md). This file adds detail and does not repeat what they say.

## 0. Conventions and identities

- **Main addresses.** Main addresses are runtime VAs in the Apollo main image, which loads at `0x00438000`. To get the OTA file offset, compute `VA − 0x438000 + 0x20`; this skips the 32-byte OTA header. `pre-consolidation:g2/analysis/iom-fdnb-stock-lineage-20261009-implementation/REPORT.md`
- **Bootloader addresses.** "BL" addresses refer to the Even bootloader raw image, which loads at `0x00410000`. That image is 148,599 B with SHA-256 `f89a4c4657537cec6bfc572bdb8318866309b90a5d180c4307680d39824167b5`. `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/upstream-worker/REPORT.md`
- **Image identities.** These are cited throughout the experiments:

| Object | Size | SHA-256 |
|---|---:|---|
| Main OTA payload (with 32-B header) | 3,523,396 | `36c5b0e499a68ac2493a497bdab9740fd3e7027730c26a9094eca47268a27863` |
| Main stripped image (base `0x438000`) | 3,523,364 | `19044a72bdfeb04c6b1b104d87da7b98e13cc18928528d84d999b6bcc0ba9701` |
| Locked bundle | 4,301,227 | `f4dfb0b49ad3de3c2daf17f8a27a157c3dc98411d6a0d3ab2cfd0918f41b9afa` |
| Whole-payload analysis ELF (`.text` maps all main bytes at `0x437fe0`) | — | `36c9b79de3b961d36ad343a1402a112298603111cbe1d5875e1b471694159d1a` |

  Sources: `pre-consolidation:g2/analysis/kernel-tick-candidate-20261010/REPORT.md`, `pre-consolidation:g2/analysis/firmware-byte-map-2026-10-05/README.md`, `pre-consolidation:g2/analysis/rea-wide-mapping-exhaustion-20261010-daybreak-low/REPORT.md`.
- **Main vector and extent.** The main vector holds SP `0x2007FB00` and reset `0x005E4233`. The raw main image spans `0x00438000–0x00794324`; the wrapper header is at `0x00437FE0`. `pre-consolidation:g2/analysis/internal-sdk-discovery-2026-10-09/EMULATOR-HARDWARE-CONTRACTS.md`
- **Upstream reference pins.** These pins recur below:
  - Ambiq HAL public replay `5efc0228528a8adce5eae0d226fac85d2551eb3b`, file revision `release_sdk5p1p0-366b80e084`.
  - Cordio public r20.05c `3656312d6b73e2a2c1c8b33ee0385bc199dd97e6`.
  - FreeRTOS V10.5.1 `def7d2df2b0506d3d249334974f51e427c17a41c`.
  - FlashDB 2.1.1 `714d6159e7e6afb267a3953756abca445c350e61`.
  - The user-supplied AmbiqSuite 5.2.0 zip: SHA-256 `d9751350ef593b306838792a64a5620e4912c84ddf32dc9ff6aacd5cca049cad`, 907,382,158 B, 30,485 members, `release_sdk5p2p0_66487dd10`, dated 2026-07-24.

  Sources: `pre-consolidation:g2/analysis/ambiq-mspi-lifecycle-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/ambiq-520-iar-nema-acquisition-2026-10-09-source-track/REPORT.md`.

---

## 1. IAR startup, scatter loading and runtime

### 1.1 Stock 2.2.6.10 main scatter table `0x0075D3C8..0x0075D410`

The table has five destination contracts, and all of them use **absolute** addresses. Neither handler's r9/static-base-relative (RWPI) flag is set. A byte-identical rebuild must reproduce these rows, their order and their handler choice. `pre-consolidation:g2/analysis/iar-scatter-destination-discriminator-20261010-daybreak/REPORT.md`

| Row | Handler | Input (packed len / bytes) | Destination | Output |
|---|---|---|---|---|
| zero-init | `__iar_zero_init3` `0x005FA01E` | len `0x70AF0` | `0x20004558` | zero fill |
| zero-init | same | len `0x240FD4` | `0x2013BE70` | zero fill |
| `0x75D3E0` | decompressor `0x0043A11F` (Thumb) | `0x2C` → 22 B at `0x79430E` | `0x00000040` (ITCM) | 24 B |
| `0x75D3F0` | same | `0x54E0` → 10,864 B at `0x79189E` | `0x20000000` | 17,752 B (`0x4558`) |
| `0x75D400` | same | `0x434E` → 8,615 B at `0x78F6F7` | `0x20080000` | 769,646 B |

- The three compressed inputs form one gapless tail at the end of the image, in reverse row order: `[0x78F6F7,0x79189E)`, `[0x79189E,0x79430E)`, `[0x79430E,0x794324)`. The last range ends at the image end. `pre-consolidation:g2/analysis/iar-scatter-destination-discriminator-20261010-daybreak/REPORT.md`
- **Flag bits.** In a zero-init descriptor, bit 0 of the destination word selects `r9 + word − 1`. In a decompressor row, bit 0 of the packed length selects static-base-relative addressing. `pre-consolidation:g2/analysis/iar-scatter-destination-discriminator-20261010-daybreak/REPORT.md`
- **`__iar_zero_init3` quirk.** It subtracts 4 and writes one word before it tests the loop condition. Lengths 1–3 therefore underflow, so valid lengths are 0 or ≥ 4. `pre-consolidation:g2/analysis/iar-runtime-c-candidates-20261010-sol/REPORT.md`
- **ITCM `0x40` is initialized from the packed stream.** The 22-byte input decodes to 24 bytes in the current Unicorn replay. The first six are `01 38 fd d1 70 47` (`subs r0,#1; bne 0x40; bx lr`). The first static decode is in `pre-consolidation:g2/analysis/ambiq-critical-2026-10-05/REPORT.md`.
- **SRAM init stream verified.** The `0x20000000` stream (record `0x75D3F4`) was decoded independently in Python and by executing the original decoder `0x43A11E`. The two results agree. `pre-consolidation:g2/analysis/bq27427-descriptor-binding-2026-10-09/REPORT.md`

**Stock release changes.** All ten archive entries use the same dispatcher
instructions and the same decoder at `0x43A11E`. The startup branch and
dispatcher literals identify a 72-byte table for each image. Direct Unicorn
replays of its three decoder rows used both zero and `0xA5` initial RAM
patterns. Every replay consumed the full compressed spans, read back-references
from initialized output, and produced identical decoded hashes for the two
patterns. The 2.2.6.10 outputs match the earlier reviewed replay hashes.

| Stock release | Table address | Decoded bytes at `0x20000000` | Decoded bytes at `0x20080000` | Trailing zero bytes |
|---|---:|---:|---:|---:|
| 2.2.6.10 | `0x75D3C8` | 17,752 | 769,646 | 0 |
| 2.2.7.14 | `0x765104` | 17,781 | 769,990 | 1 |
| 2.2.8.4 | `0x7660C0` | 18,729 | 769,990 | 0 |
| 2.2.9.22 | `0x784CE0` | 19,869 | 741,544 | 3 |
| 2.2.10.10 | `0x788AC4` | 19,869 | 741,544 | 1 |
| 2.3.0.24 | `0x7914F0` | 21,801 | 741,788 | 3 |
| 2.3.2.14 | `0x7B58C4` | 30,538 | 609,328 | 1 |
| 2.4.0.24 | `0x78058C` | 30,855 | 583,388 | 1 |
| 2.4.1.4 | `0x783A28` | 30,868 | 583,388 | 0 |
| 2.5.0.14 | `0x798520` | 32,021 | 586,464 | 2 |

Every release also decodes 24 bytes at `0x40`. From 2.3.2.14 onward the
encoded DTCM span comes before the SSRAM span in the image. Earlier releases
store them in the reverse order. The compressed spans abut in each image.
The trailing bytes are outside all three encoded spans and end at a
four-byte boundary. [Per-release spans and hashes](../../evidence/g2-apollo-main-startup-by-release.json)

A fresh 2.2.6.10-to-2.2.7.14 Apollo application comparison found 101
candidate starts absent from the maintained 2.2.7.14 symbol TSV. One hundred
have exact entries in the separate named table, and 98 fall within
eleven broad maintained ranges. All 101 candidate spans match their stock
byte hashes. The broad ranges still need boundary review before the symbol
census can be corrected; these counts do not establish pseudocode coverage.
[First-release symbol census delta](../../evidence/g2-apollo-22714-symbol-census-delta.json)

The `0x0047ECC6..0x0047EE12` aggregate has since been reviewed and split
into `tracepoint_write_state`, `tracepoint_read_state`, and
`tracepoint_pull_backend_init` in the maintained 2.2.7.14 symbol table.
Their starts, returns, internal calls, contiguous byte spans, and stock
hashes support the split. The census counts above describe the table before
this correction; other differences still require review.
[Tracepoint boundary review](../../evidence/g2-apollo-22714-tracepoint-boundary-review.json)

The `0x004AE490..0x004AE4F0` aggregate has also been split into the new
`box_detect_set_case_info` function and the relocated `box_detect_get_soc`
getter. The setter returns at `0x004AE4E6`; the getter starts at
`0x004AE4E8`, reads byte zero of the case-state record, and returns at
`0x004AE4EE`. Both new spans match the authenticated stock image.
[Case-state boundary review](../../evidence/g2-apollo-22714-case-state-boundary-review.json)

The 2.2.7.14 BLE diagnostic aggregate `0x004B9938..0x004BA900` has
been split into 51 contiguous named spans. Each span begins on a Thumb
instruction, contains a terminal return, and hashes to the archived stock
image. Four spans include aligned data after the return; those bytes remain
within their recorded spans. This resolves the 50 generated-only starts
inside this aggregate, without establishing source or pseudocode completeness.
[BLE diagnostic boundary review](../../evidence/g2-apollo-22714-ble-diag-boundary-review.json)

The adjacent `0x004BA910..0x004BB340` aggregate has been split into
eleven contiguous BLE diagnostic and communication spans. Two extents in
the separate named table needed correction: `ble_diag_init` now includes
the complete word at `0x004BB224..0x004BB228`, and
`ble_comm_link_of_conn` includes its return at `0x004BB33E`. Each revised
span hashes to the stock image and contains a terminal return.
[BLE tail boundary review](../../evidence/g2-apollo-22714-ble-tail-boundary-review.json)

Three smaller 2.2.7.14 aggregates have been split into nine functions:
three FlashDB trace-window functions at `0x005469F8..0x00546AA6`, four
PMIC charger-temperature setters at `0x00564336..0x00564376`, and two
PMIC ADC interval setters at `0x00564940..0x005649F0`. Every recorded
span is contiguous within its aggregate, ends in a Thumb return, and
matches the stock bytes.
[FlashDB and PMIC boundary review](../../evidence/g2-apollo-22714-flashdb-pmic-boundary-review.json)

The maintained 2.2.7.14 teleprompt CLI row started six bytes before its
actual handler and ran through the following legalregulatory handler.
The corrected starts are `0x00587A88` and `0x00587E10`, respectively;
both spans end at their Thumb returns and match the stock image. The
preceding six bytes `0x00587A82..0x00587A88` remain an explicit data gap.
This applies the correction already recorded in the version's
`functions.tsv` and `PROGRESS.md` to the maintained symbol table.
[Teleprompt boundary review](../../evidence/g2-apollo-22714-teleprompt-boundary-review.json)

The broad 2.2.7.14 line-view row `0x00590198..0x0059077C` has been
split into ten named teleprompt line-view functions. Each begins at a
decoded Thumb instruction, ends at a return, and matches its stock-byte
hash. The four-byte zero pad `0x005904E4..0x005904E8` and the
`0x00590726..0x0059077C` literal/data region remain gaps between or after
function rows; the latter is targeted by a PC-relative load in the
rebalance function.
[Line-view boundary review](../../evidence/g2-apollo-22714-line-view-boundary-review.json)

The first twelve functions in the 2.2.7.14 line-cache aggregate form a
contiguous reviewed prefix `0x0059137A..0x00591B92`. Their starts,
returns, and stock hashes were checked. The remaining
`0x00591B92..0x005927A0` bytes stay in one unverified residual row
because later named candidates are separated by code-or-data gaps that
need review.
[Line-cache prefix boundary review](../../evidence/g2-apollo-22714-line-cache-prefix-boundary-review.json)

The former residual `0x00591B92..0x005927A0` has now been separated into
six more named line-cache functions and seven literal/data regions. Each
function ends at a Thumb return and matches its stock hash. Across the
seven gaps, 95 aligned words have flash- or RAM-like addresses and 195
PC-relative loads from outside the gaps target them; two gaps also begin
with zero alignment padding. The data regions remain outside function
symbol rows.
[Line-cache suffix boundary review](../../evidence/g2-apollo-22714-line-cache-suffix-boundary-review.json)

The 2.2.7.14 PMIC common-helper aggregate
`0x00594A58..0x00594B14` has been split into round, absolute-value,
and exponential helpers. Each span matches the stock bytes and has a
Thumb return. A two-byte zero pad after the middle helper remains in
its recorded span.
[PMIC common-helper boundary review](../../evidence/g2-apollo-22714-pmic-common-boundary-review.json)

The remaining genuine generated-only starts from the first-release
Apollo comparison have been reconciled: `ble_diag_stall_pack` is a
16-byte function between the BLE ranges; `draw_letter_cb` begins at
`0x005457EC`, before the old maintained row; and
`Teleprompt_common_data_handler` begins at `0x0058F852` and spans two
old fragments. Their corrected spans match stock bytes. Two starts still
reported by the old ported TSV are stale interior/data candidates, not
additional functions; this does not resolve the maintained-only starts
or other symbol-table discrepancies.
[Final generated-only start review](../../evidence/g2-apollo-22714-final-generated-only-start-review.json)

The last two maintained-only starts from that comparison were interior
fragments. `teleprompt_action_page_data` runs
`0x005930B0..0x00593192`, encompassing the old `FUN_00593156` row.
At `0x005BEBCE..0x005BED6C`, the two layout functions had been
misnamed and split: the short refresh helper comes first, followed by
`layout1_set_ble_connected`, which encompasses old `FUN_005bec90`.
After correction, the only start-set differences are the known
legalregulatory handler omitted by the heuristic port and its two
already classified false positives.
[Maintained-only start review](../../evidence/g2-apollo-22714-maintained-only-start-review.json)

Adjacent-release review found that the old `0x00446A5A` split in
2.2.7.14 was also inside `_fileCmdParse`. The command parser spans
`0x0044577C..0x00446F58` in 2.2.7.14 and
`0x00445794..0x00446F70` in 2.2.8.4, including inline and trailing
data. The ported `0x00446A72` start in 2.2.8.4 is interior code;
the maintained `0x00446BB8` is inline data and `0x00446C06` is
interior code. Both maintained tables now use the full stock-byte span.
[OTA command parser boundary review](../../evidence/g2-apollo-ota-command-parser-boundary-review.json)

The 2.2.8.4 maintained symbol table omitted the four-byte
`ko_plural_fn` callback at `0x00460396..0x0046039A`. Its named entry
and `movs r0, #5; bx lr` body distinguish it from the neighboring
plural callbacks at separate addresses.
[Korean plural callback boundary review](../../evidence/g2-apollo-2284-korean-plural-boundary-review.json)

The broad 2.2.8.4 tracepoint row `0x0047ECEA..0x0047EE36`
contains three separately returning functions. Its following gap also
contains a 22-byte cleanup helper at `0x0047EE36..0x0047EE4C`;
the corresponding helper in 2.2.7.14 is at
`0x0047EE12..0x0047EE28`. Both gaps leave the following eight data
bytes outside the function rows.
[2.2.8.4 tracepoint boundary review](../../evidence/g2-apollo-2284-tracepoint-boundary-review.json)

The 2.2.8.4 case-information row combined the setter and the
eight-byte `box_detect_get_soc` getter. Both separately returning
functions match their reviewed 2.2.7.14 stock bytes exactly.
[2.2.8.4 case-information boundary review](../../evidence/g2-apollo-2284-box-case-boundary-review.json)

The two broad 2.2.8.4 BLE diagnostic rows and their intervening gap
contain 63 reviewed functions. Every start and end moves `0x24` from
the corresponding 2.2.7.14 function; the adjacent release diff classifies
all as moved, and every 2.2.8.4 span matches its stock-byte hash.
The gap includes `ble_diag_stall_pack` at
`0x004BA924..0x004BA934`.
[2.2.8.4 BLE diagnostic boundary review](../../evidence/g2-apollo-2284-ble-diagnostic-boundary-review.json)

The maintained 2.2.8.4 IMU stop routine had a false split at
`0x004A8098`, inside its final store and return sequence. Its full
stock span is `0x004A7FA8..0x004A80BC`, including the data tail,
matching the reviewed 2.2.7.14 span shifted by `0x24`.
[2.2.8.4 IMU stop boundary review](../../evidence/g2-apollo-2284-imu-stop-boundary-review.json)

Both 2.2.7.14 and 2.2.8.4 had interior splits in the bootloader flag
and following bond-record diagnostic functions. In 2.2.8.4, the actual
spans are `0x00479720..0x00479884` and
`0x00479884..0x0047A30C`; the two 2.2.7.14 spans begin `0x24`
earlier. Each includes its stock data tail up to the next prologue.
[OTA and bond-record boundary review](../../evidence/g2-apollo-ota-bond-record-boundary-review.json)

In 2.2.9.22, `OTA_FileSystemSetBootloaderFlag` begins at
`0x0047F626` and `PrintSmpDbRecord` begins at `0x0047F784`.
The latter runs through `0x00480220`; three intervening maintained
starts were interior instructions, including two second halfwords
of 32-bit Thumb instructions. Both semantic names remain inferred.
[2.2.9.22 OTA and SMP span review](../../evidence/g2-apollo-22922-ota-smp-span-review.json)

The 2.2.9.22 `_otaRxNextPacketTimeout` callback begins at its push
prologue at `0x0049BBD8` and ends at `0x0049BC40`. The maintained
`0x0049BBE8` start was interior logging setup, also falsely matched
to a two-byte `atoi` candidate.
[2.2.9.22 OTA timeout entry review](../../evidence/g2-apollo-22922-ota-timeout-entry-review.json)

The broad PMIC callback region beginning at `0x005160C2` in
2.2.7.14 resolves into five functions separated by two alignment
gaps. The corresponding 2.2.8.4 starts are
`0x005160E6`, `0x00516160`, `0x0051621E`, `0x0051626C`,
and `0x00516308`. Each boundary is `0x24` later in 2.2.8.4;
the names remain generic pending semantic review.
[PMIC callback boundary review](../../evidence/g2-apollo-pmic-callback-boundary-review.json)

In 2.2.9.22, the corresponding unnamed PMIC-adjacent functions start
at `0x00526A62`, `0x00526ADC`, `0x00526B9A`, `0x00526BE8`, and
`0x00526C84`. Four were omitted from the maintained table; the fifth
had an old generic address as its name. Two-byte gaps remain outside
the function spans, and all five semantic roles are unverified.
[2.2.9.22 unnamed PMIC boundary review](../../evidence/g2-apollo-22922-pmic-unnamed-boundary-review.json)

The 2.2.8.4 FlashDB trace aggregate
`0x00546A1C..0x00546ACA` contains three separately returning
helpers. Their boundaries and order match the reviewed 2.2.7.14
helpers shifted by `0x24`.
[2.2.8.4 FlashDB boundary review](../../evidence/g2-apollo-2284-flashdb-boundary-review.json)

The corresponding 2.2.9.22 FlashDB trace interval
`0x0055820C..0x005582BA` also contains three separately returning
helpers, at `0x0055820C`, `0x00558240`, and `0x00558284`.
[2.2.9.22 FlashDB trace boundary review](../../evidence/g2-apollo-22922-flashdb-trace-boundary-review.json)

Two 2.2.8.4 PMIC aggregates contained four charger temperature
setters and two ADC measurement interval setters. All six have
separate push and return pairs, matching reviewed 2.2.7.14
functions shifted by `0x24`.
[2.2.8.4 PMIC setters boundary review](../../evidence/g2-apollo-2284-pmic-setters-boundary-review.json)

The corresponding 2.2.9.22 charger-temperature aggregate has four
setters at `0x005773F6..0x00577436`; the ADC measurement-interval
aggregate has two setters at `0x00577A00..0x00577AB0`. Each has its
own prologue and return, with names inferred from the prior release.
[2.2.9.22 PMIC setters boundary review](../../evidence/g2-apollo-22922-pmic-setters-boundary-review.json)

The broad 2.2.8.4 line-view row
`0x005901D0..0x005907B4` contains ten functions matching the
reviewed 2.2.7.14 boundaries shifted by `0x38`. A four-byte gap and
the trailing data region remain outside their function rows.
[2.2.8.4 line-view boundary review](../../evidence/g2-apollo-2284-line-view-boundary-review.json)

The 2.2.9.22 line-view block at `0x005A325C..0x005A37EA`
contains ten functions. The maintained table omitted eight starts,
grouped two functions into one row, and left the highlight helper
generic. Changed-body names remain inferred.
[2.2.9.22 line-view boundary review](../../evidence/g2-apollo-22922-line-view-boundary-review.json)

The 2.2.8.4 line-cache aggregate
`0x005913B2..0x005927D8` contains eighteen functions matching the
reviewed 2.2.7.14 starts and ends shifted by `0x38`. Seven data
gaps, including the trailing region, remain outside those rows.
[2.2.8.4 line-cache boundary review](../../evidence/g2-apollo-2284-line-cache-boundary-review.json)

The 2.2.9.22 line-cache aggregate at `0x005A452E..0x005A5954`
also contains eighteen functions in the reviewed order. Seven short
inter-function or trailing regions remain outside the new function
spans.
[2.2.9.22 line-cache boundary review](../../evidence/g2-apollo-22922-line-cache-boundary-review.json)

The 2.2.8.4 PMIC common-helper aggregate
`0x00594A90..0x00594B4C` resolves into the round, fabs, and exp
helpers, each matching its reviewed 2.2.7.14 span shifted by
`0x38`.
[2.2.8.4 PMIC common-helper boundary review](../../evidence/g2-apollo-2284-pmic-common-boundary-review.json)

The corresponding 2.2.9.22 aggregate
`0x005A7EC8..0x005A7F84` likewise contains separate round, fabs,
and exp helpers. The fabs span includes two zero alignment bytes.
[2.2.9.22 PMIC common-helper boundary review](../../evidence/g2-apollo-22922-pmic-common-boundary-review.json)

The 2.2.8.4 teleprompt CLI starts at its prologue
`0x00587AAC`, after six bytes of preceding data, and ends at
`0x00587E34`. The separate legalregulatory handler runs through
`0x00587E4E`. Later, `Teleprompt_common_data_handler` spans
`0x0058F88A..0x0058F9D4`; the two old starts inside it were
interior fragments.
[2.2.8.4 teleprompt boundary review](../../evidence/g2-apollo-2284-teleprompt-boundary-review.json)

The 2.2.8.4 `teleprompt_action_page_data` function spans
`0x005930E8..0x005931CA`. Its old split at `0x0059318E` was
interior arithmetic; the function returns at `0x005931C8`.
[2.2.8.4 page-data action boundary review](../../evidence/g2-apollo-2284-page-data-action-boundary-review.json)

In 2.2.9.22, the corresponding changed action spans
`0x005A624A..0x005A6344`. The maintained split at `0x005A62F0`
was interior arithmetic; the function returns at `0x005A632A`
before its data tail.
[2.2.9.22 page-data action span review](../../evidence/g2-apollo-22922-page-data-action-span-review.json)

In 2.2.8.4, `layout1_refresh_kind3_slots` spans
`0x005BEC06..0x005BEC34`; `layout1_set_ble_connected` then spans
`0x005BEC34..0x005BEDA4`, including its data tail. The maintained
starts at `0x005BECC8` and `0x005BED5E` were interior fragments.
[2.2.8.4 layout slots boundary review](../../evidence/g2-apollo-2284-layout-slots-boundary-review.json)

In 2.2.9.22, the two corresponding functions span
`0x005CFEF6..0x005CFF24` and `0x005CFF24..0x005D0094`.
The latter returns at `0x005D0028` before its data tail. Two
maintained starts inside it were not function entries.
[2.2.9.22 layout-slot span review](../../evidence/g2-apollo-22922-layout-slot-span-review.json)

The LVGL spinbox region contains two functions in both adjacent
releases. In 2.2.8.4, `lv_spinbox_updatevalue` occupies
`0x005D285A..0x005D29B0` including its data tail; a separate,
still unnamed function occupies `0x005D29B0..0x005D2A60`.
The 2.2.7.14 pair starts `0x38` earlier.
[Spinbox boundary review](../../evidence/g2-apollo-spinbox-boundary-review.json)

The 2.2.9.22 unnamed function following `lv_spinbox_updatevalue`
occupies `0x005E3C40..0x005E3CF0`. Its code returns at
`0x005E3CE2`; the remaining bytes are a data tail before
`lv_spinner_constructor`.
[2.2.9.22 spinbox-adjacent boundary review](../../evidence/g2-apollo-22922-spinbox-adjacent-boundary-review.json)

Another unnamed LVGL-adjacent function occupies exactly 256 bytes
in each of 2.2.7.14, 2.2.8.4, and 2.2.9.22. Its starts are
`0x005D0000`, `0x005D0038`, and `0x005E12C8`, respectively.
The first was omitted; the other maintained starts fell in the
preceding data prefix. All three have a complete prologue-to-return
decode, but their semantic role is still unknown.
[LVGL unnamed entry boundary review](../../evidence/g2-apollo-lvgl-unnamed-entry-boundary-review.json)

`_Scanf` starts with a full prologue at `0x004D5D90` in 2.2.7.14
and `0x004D5DB4` in 2.2.8.4, immediately after two alignment
bytes. The previously maintained entries at `0x004D5E48` and
`0x004D5E80` were interior parser instructions; the ported
`0x004D5E6C` candidate was interior too.
[_Scanf entry boundary review](../../evidence/g2-apollo-scanf-entry-boundary-review.json)

In 2.2.9.22, `_Scanf` starts at the matching prologue at
`0x004E197C` and runs through `0x004E2456`. The formerly maintained
`0x004E1F88` start is an interior loop block that branches backward.
[2.2.9.22 `_Scanf` entry review](../../evidence/g2-apollo-22922-scanf-entry-review.json)

The 2.2.8.4 `draw_letter_cb` begins at
`0x00545810`, after two alignment bytes, and runs through
`0x00545B70` including its data tail. Both `0x00545844` and
`0x00545868` were interior candidate starts.

The corresponding 2.2.9.22 callback begins at `0x00557000` and
runs through `0x00557360`. Its maintained `0x00557034` start was
another interior instruction.
[2.2.9.22 draw-letter entry review](../../evidence/g2-apollo-22922-draw-letter-entry-review.json)
[2.2.8.4 draw-letter boundary review](../../evidence/g2-apollo-2284-draw-letter-boundary-review.json)

The four following stock release comparisons also have raw-byte-verified
symbol-census differences. The historical first two boundaries had 6/7 and 7/1
generated-only/maintained-only starts. The 2.2.9.22-to-2.2.10.10 and
2.2.10.10-to-2.3.0.24 boundaries have 57/231 and 60/375 respectively.
These are differences between a heuristic port and maintained tables;
each affected boundary needs review before changing either table.
[Following early-release census deltas](../../evidence/g2-apollo-early-release-symbol-census-deltas.json)

At the 2.2.10.10 boundary, `AgingTest_common_data_handler` remains
byte-identical at `0x0043C400..0x0043C450`. The maintained `heap_free`
row at `0x0043C408` began at an instruction inside that function and
has been replaced with the full stock span.
[2.2.10.10 AgingTest entry review](../../evidence/g2-apollo-221010-agingtest-entry-review.json)

The 2.2.10.10 `0x0043D0F6..0x0043D534` log-adjacent aggregate
contains eleven separate Thumb functions. Their prologues and returns
have been split into contiguous stock-hashed spans, retaining literal
and alignment data after three returns. The functions remain unnamed
until their semantics are reviewed.
[2.2.10.10 log-adjacent boundary review](../../evidence/g2-apollo-221010-log-adjacent-boundary-review.json)

The 2.2.10.10 fade-in opacity thunk is at `0x00469CD0`; the matching
fade-out thunk is at `0x00469D2A`, after the fade-in starter and before
the fade-out callback. The duplicate fade-out label at the first thunk
was removed, leaving one symbol per entry.
[2.2.10.10 fade-thunk alias review](../../evidence/g2-apollo-221010-fade-thunk-alias-review.json)

The 2.2.10.10 display input handler begins at `0x0044492A` and
returns at `0x0044532A`. Three maintained rows had partitioned its
interior, while the heuristic candidate also started inside it. The
full `0x0044492A..0x0044532C` span now has one stock-hashed row.
[2.2.10.10 input-event boundary review](../../evidence/g2-apollo-221010-input-event-boundary-review.json)

The 2.2.10.10 `0x00466C6C..0x004671D8` menu-adjacent row
contained six distinct functions. Their prologues and returns now
bound six stock-hashed ranges, with intervening literal data retained
inside the appropriate ranges. Their semantics remain unverified.
[2.2.10.10 menu-adjacent boundary review](../../evidence/g2-apollo-221010-menu-adjacent-boundary-review.json)

Another 2.2.10.10 menu row at `0x00467C54..0x00468304` contained
two functions. The second starts at `0x00467EB4`; both now have
separate stock-hashed spans that retain their trailing data.
[2.2.10.10 second menu boundary review](../../evidence/g2-apollo-221010-menu-second-boundary-review.json)

The 2.2.10.10 BLE event/connection region from `0x00475100` through
`0x00475848` contains seventeen short functions. The maintained table
had started at the second function and grouped the rest. Reviewed
prologues or leaf entries, returns, and intervening data now bound
seventeen stock-hashed ranges; most names remain address-based.
[2.2.10.10 BLE event boundary review](../../evidence/g2-apollo-221010-ble-event-boundary-review.json)

The following 2.2.10.10 security-event region has three separate
entries at `0x00475908`, `0x00475988`, and `0x0047599C`. The latter
two were omitted from the maintained table; all three now have
stock-hashed ranges with their data tails preserved.
[2.2.10.10 BLE security-neighbor review](../../evidence/g2-apollo-221010-ble-security-neighbor-review.json)

The 2.2.10.10 UX peer-adjacent aggregate
`0x0047EF50..0x0047F1B0` contained five separate functions. Each
now has its own stock-hashed range based on an entry prologue and
terminal return. Their semantic names remain unresolved.
[2.2.10.10 UX peer-adjacent boundary review](../../evidence/g2-apollo-221010-ux-peer-adjacent-boundary-review.json)

The next 2.2.10.10 UX BLE peer row,
`0x0047F280..0x004800F4`, held seven separate functions. The
heuristic starts at `0x0047F89C` and `0x00480046` were interior
positions in the sixth function. Seven stock-hashed spans now follow
the reviewed prologues, returns, and intervening data.
[2.2.10.10 UX BLE peer boundary review](../../evidence/g2-apollo-221010-ux-ble-peer-boundary-review.json)

The 2.2.10.10 `PrintSmpDbRecord` entry starts at `0x00480A4C`
and returns at `0x004814B8`; its literal tail reaches the next
prologue at `0x004814EC`. The overlapping maintained
`0x00480B66` row and heuristic `0x00480F0A` start were both
inside this function. One full stock-hashed row now covers it.
[2.2.10.10 SMP record boundary review](../../evidence/g2-apollo-221010-smp-record-boundary-review.json)

In genuine stock 2.3.0.24, `SyncScheduleManagerInit` returns before
the separate UART semaphore callback at `0x00468870`; its former
range included that callback. The `0x00480FCE` candidate begins on
a call inside `PrintSmpDbRecord`, so its overlapping row was removed.
Both retained ranges match their stock-image bytes.
[2.3.0.24 overlap span review](../../evidence/g2-apollo-23024-overlap-span-review.json)

The genuine stock 2.3.0.24 `iar_expf` row also covered unrelated
runtime and fuel-gauge functions. Its entry occupies
`0x0043BA98..0x0043BAF2`; a branch at `0x0043BABA` reaches its
out-of-line continuation at `0x0043BFD0..0x0043C08E`. The table now
records these as two stock-hashed spans of one function, leaving the
intervening rows distinct.
[Apollo expf split-body evidence](../../evidence/g2-apollo-expf-split-body.json)

The same two spans are now represented separately for stock
2.2.6.10, 2.2.7.14, 2.2.8.4, 2.2.9.22, and 2.2.10.10. Each release's
entry bytes and the shared continuation bytes match the hashes in
the split-body evidence.

Four 2.3.0.24 overlaps remain by design: the general `__aeabi_memcpy`
path shares its aligned `__aeabi_memcpy4` entry, while `op_i`,
`cf2_hintmap_dump`, and `Ins_SANGW` each use the preceding function's
terminal `BX LR` as their entire body. These are shared instructions,
not separate-body boundary errors.
[2.3.0.24 shared-entry review](../../evidence/g2-apollo-23024-shared-entry-review.json)

The maintained 2.2.6.10 table also carried seven oversized analyzer
envelopes, one spanning over 1.8 MB. Each crossed many separately named
function starts and was already rejected or unverified. Those seven
rows were removed from the active symbol table and preserved in the
evidence record. Its only remaining interval overlap is the shared
`__aeabi_memcpy4` entry inside `__aeabi_memcpy`.
[2.2.6.10 oversized-envelope review](../../evidence/g2-apollo-22610-oversized-envelope-review.json)

The genuine stock 2.3.2.14 Apollo image now has an initial
9,629-row symbol table. Six duplicate-start groups from the version
diff were resolved by checking stock callee targets, neighboring
functions, and returns. Every retained row matches the new image
bytes. The two old candidates for `crc16_ccitt` and
`navigation_anim_set_y_exec_cb` mapped onto unrelated new functions;
their 2.3.2.14 counterparts remain unresolved. The table remains a
mapping candidate, with heuristic starts and names requiring further
review.
[2.3.2.14 initial symbol review](../../evidence/g2-apollo-23214-initial-symbol-review.json)

The navigation container-B thunks in 2.2.9.22, 2.2.10.10, and
2.3.0.24 are two separate eight-byte functions: one calls the show
animation, the other calls the hide animation. The latter had been
grouped with following data as a 126-byte anonymous row, and the
former was misnamed in two releases. Both stock-hashed boundaries
and their callee targets are now recorded.
[Navigation container thunk review](../../evidence/g2-apollo-navigation-container-thunks-review.json)

The 2.2.9.22 `heap_free` candidate at `0x005256B0` began in the
second halfword of a `BL` inside `CALLBACK_MGR_CreateNode`. It was a
false remap from the 2.2.8.4 thunk and is removed. A corresponding
2.2.9.22 heap wrapper has not been located.
[2.2.9.22 false heap-free remap](../../evidence/g2-apollo-22922-false-heap-free-remap.json)

After these boundary repairs, the remaining symbol interval overlaps
from 2.2.6.10 through 2.2.10.10 are shared instructions: the aligned
`__aeabi_memcpy4` entry lies inside the general copier, and later
`op_i`, `cf2_hintmap_dump`, and `Ins_SANGW` bodies share a preceding
function's terminal `BX LR`. The exact stock-hashed rows are recorded
per release.
[Early-release shared entries](../../evidence/g2-apollo-early-release-shared-entries.json)

The `0x0043C7CC` aggregate in 2.2.9.22, 2.2.10.10, and 2.3.0.24
contained three separate functions. The 2.3.2.14 candidate already
bounded the first but omitted a 14-byte leaf immediately after it.
The reviewed entries and returns now split all four stock tables into
their observed code spans. Their semantic names and the middle
function's 2.3.2.14 fate remain unresolved.
[Apollo 0x43C7CC aggregate split](../../evidence/g2-apollo-43c7cc-aggregate-split.json)

The separated compress-log bodies can be correlated with the in-tree
source: synchronization-object initialization, OTA log-rotation marking
in the three earlier releases, ring distance, consume, and two peek
paths. The former version-diff labels had shifted `compress_log_mutex_init`
onto the ring-consume body and the next two ring names onto later
functions. The corrected names are recorded with stock-hashed spans;
their C recompilation remains unproven.
[Compress-log role review](../../evidence/g2-apollo-compress-log-role-review.json)

The adjacent compressed-log output entries also have distinct roles
from 2.2.9.22 onward. The normal path suppresses output from the
draining task and may request a normal flush; the urgent path permits
that task, requests an urgent flush after queuing, and returns its
request sequence. The former anonymous/`compress_log_output` labels
are corrected across four stock releases.
[Compressed-log output paths](../../evidence/g2-apollo-compress-log-output-paths.json)

The following `0x0043D0F6..0x0043D534` region contains eleven flush
functions in 2.2.9.22, 2.2.10.10, and genuine stock 2.3.0.24. The
first release's aggregate was split, the second release's anonymous
entries were given source-backed roles, and the third release's gap
was mapped. All spans have release-specific stock hashes. The role
correlation is inferred and does not prove byte-identical C output.
[Compressed-log flush split](../../evidence/g2-apollo-compress-log-flush-split.json)

The 2.3.2.14 flush region moved to `0x0043CFC2..0x0043D410`.
Twelve Thumb entries replace four broad candidates and the intervening
gaps. Eleven follow the prior release's flush routine order; the new
22-byte entry at `0x0043CFC2` calls the urgent flush kick.
[2.3.2.14 compressed-log flush split](../../evidence/g2-apollo-23214-compress-log-flush-split.json)

The new entry is a startup one-shot request: `_thread_manager` calls
it at `0x004DD5E6`; it tests RAM byte `0x20078605`, sets that byte
once, and calls the urgent flush kick. Its semantic symbol is inferred
from stock instructions; source C remains unproven.
[2.3.2.14 initial flush request](../../evidence/g2-apollo-23214-initial-flush-once.json)

In 2.2.6.10 through 2.2.8.4, the nearby apparent gaps at
`0x0043C758..0x0043C7CC`, `0x0043D0E0..0x0043D144`, and
`0x0043DA60..0x0043DACC` are pointer-rich data. Every aligned word
in the first two ranges is a flash or RAM address; the third also
contains five small scalar words. They remain outside the function
tables, with hashes pinned for each stock release.
[Early Apollo log data gaps](../../evidence/g2-apollo-early-log-data-gaps.json)

From 2.2.9.22 through 2.3.2.14, the compact-log output-mask
getter and the adjacent level-policy setter/getter are distinct
six-byte functions. The first two releases had folded the latter
pair into a 280-byte aggregate; the two later tables omitted them.
Their shared RAM literals show two consecutive bytes, with addresses
that change between releases. The following rate limiter remains a
separate function. The prior 2.2.10.10 and later getter label had
incorrectly assigned the level-policy role to the output-mask getter.
[Apollo log policy accessor split](../../evidence/g2-apollo-log-policy-accessor-split.json)

The 2.3.0.24 and 2.3.2.14 tables also contained a false four-byte
`heap_free` row at `0x0043C408`. Those bytes are an instruction and
conditional branch inside `AgingTest_common_data_handler`, whose
complete span is `0x0043C400..0x0043C450`. The handler has been
restored in both stock tables.
[2.3.x false heap-free aging handler](../../evidence/g2-apollo-23x-false-heap-free-aging-handler.json)

The preceding `0x0043C36E..0x0043C400` gap is two zero bytes
followed by eighteen little-endian double constants. It sits between
`iar_asin` and the aging-test handler, and its bytes are identical in
all seven stock Apollo releases reviewed here. This is a data span,
not an omitted function.
[Apollo asin constant table](../../evidence/g2-apollo-asin-constant-table.json)

The 2.2.10.10 power and RTC region
`0x00487E6E..0x00488438` contains eleven separately bounded
functions, including a small register-writing leaf at `0x00488298`.
The former aggregate stopped inside the final MCU-mode function.
All eleven ranges now match their stock bytes.
[2.2.10.10 power and RTC boundary review](../../evidence/g2-apollo-221010-power-rtc-boundary-review.json)

The 2.2.10.10 BLE master scan stop and scan functions begin at
`0x004AF778` and `0x004AF99C`. The maintained row had run through
the second function, and the heuristic starts were inside the two
bodies. Both now have separate stock-hashed extents through their
data tails; their semantic names remain inferred.
[2.2.10.10 BLE master scan boundary review](../../evidence/g2-apollo-221010-ble-master-scan-boundary-review.json)

The 2.2.10.10 BLE central handler aggregate
`0x004B4ED8..0x004B52CE` covered four functions and ended inside
the fourth. The last function runs through `0x004B55E0`, where the
next maintained entry begins. Four stock-hashed spans now follow
their reviewed prologues, returns, and data tails; semantic names
remain unverified.
[2.2.10.10 BLE central handler boundary review](../../evidence/g2-apollo-221010-ble-central-handler-boundary-review.json)

The adjacent 2.2.10.10 BLE state aggregate
`0x004C9C60..0x004CA5BE` has fourteen separate entry and return
bodies, including several short leaf functions. It is now represented
by fourteen stock-hashed ranges. The following eighteen bytes before
the next maintained aggregate are outside this review.
[2.2.10.10 BLE state boundary review](../../evidence/g2-apollo-221010-ble-state-boundary-review.json)

The eighteen bytes at `0x004CA5BE..0x004CA5D0` form a separate
BLE state-flag leaf. It reads a byte, returns a Boolean, and ends
with `BX LR` before the next push prologue. The maintained table now
records its stock-hashed range.
[2.2.10.10 BLE state-flag leaf review](../../evidence/g2-apollo-221010-ble-state-flag-leaf-review.json)

The next 2.2.10.10 BLE state neighbor aggregate,
`0x004CA5D0..0x004CBB14`, contains nineteen separate functions.
Their push or leaf entries, terminal returns, and intervening data
now have nineteen stock-hashed ranges. Semantic names remain
unverified.
[2.2.10.10 BLE state neighbor boundary review](../../evidence/g2-apollo-221010-ble-state-neighbor-boundary-review.json)

The 2.2.10.10 BLE handler aggregate
`0x004D0F5C..0x004D1904` contains four independent push/return
functions. Their boundaries and data tails now have four
stock-hashed ranges. Semantic names remain unverified.
[2.2.10.10 BLE handler boundary review](../../evidence/g2-apollo-221010-ble-handler-boundary-review.json)

The 2.2.10.10 health/watchface-adjacent aggregate
`0x00516260..0x00516F68` has seven separate push/return functions.
The heuristic recognized only one internal prologue at `0x005167BE`.
All seven now have stock-hashed ranges with their data tails retained.
[2.2.10.10 health/watchface boundary review](../../evidence/g2-apollo-221010-health-watchface-boundary-review.json)

The 2.2.10.10 compass-adjacent row
`0x0055FBE0..0x0055FD7E` contains a twelve-byte Boolean leaf and
two push/return functions. Three separate stock-hashed ranges now
precede `StartIMUCompassFunc`.
[2.2.10.10 compass-adjacent boundary review](../../evidence/g2-apollo-221010-compass-adjacent-boundary-review.json)

The 2.2.10.10 navigation container B fade-in callback begins at
`0x00562958`, after the preceding fade-out callback. The maintained
`0x00562A02` start was inside its logging path. The corrected
stock-hashed range extends through its return and data tail to
`0x00562C04`.
[2.2.10.10 navigation fade entry review](../../evidence/g2-apollo-221010-navigation-fade-entry-review.json)

Seven 2.2.10.10 navigation helpers at
`0x0056452C..0x00564CCC` were absent from the maintained table.
Their leaf or push entries and returns now have seven stock-hashed
ranges. The following reflash handler already starts at
`0x00564CCC`; the heuristic `0x00565342` start is inside it.
[2.2.10.10 navigation helpers boundary review](../../evidence/g2-apollo-221010-navigation-helpers-boundary-review.json)

The 2.2.10.10 conversation UI aggregate
`0x005C9DEC..0x005CAB28` has twenty-six reviewed function entries,
including a callable leaf at `0x005CA2C4`. Each now has a separate
stock-hashed span through the next reviewed entry. Additional leaf
discovery still requires cross-reference review.
[2.2.10.10 conversation UI boundary review](../../evidence/g2-apollo-221010-conversation-ui-boundary-review.json)

In the 2.2.10.10 FreeType hdmx pair,
`tt_face_free_hdmx` ends at `0x0061699E` after its pop return.
`tt_face_get_device_metrics` starts there, returns at
`0x006169D8`, and has two alignment bytes before the next function.
The maintained table now has two disjoint stock-hashed ranges.
[2.2.10.10 FreeType hdmx boundary review](../../evidence/g2-apollo-221010-freetype-hdmx-boundary-review.json)

The 2.2.10.10 AppDb neighbor row
`0x00482684..0x004828D8` contains two functions. The second starts
at `0x0048278C` after the first return and ends before
`_AppDbUpdateNVM`. Both ranges match stock bytes; the long trailing
data interval still needs finer classification.
[2.2.10.10 AppDb neighbor boundary review](../../evidence/g2-apollo-221010-appdb-neighbor-boundary-review.json)

The 2.2.10.10 `AppDbShowNvmStatus` row had ended at
`0x0048578E`, before its return at `0x0048584C`. Its corrected
stock-hashed extent reaches the next AppDb handler prologue at
`0x004858AC`, preserving the data after the return.
[2.2.10.10 AppDb NVM status span review](../../evidence/g2-apollo-221010-appdb-nvm-status-span-review.json)

The 2.2.10.10 BLE advertising neighbor aggregate at `0x004D1D00..0x004D2308`
contains four separate Thumb functions. Reviewed prologues and returns split it
at `0x004D1EB8`, `0x004D205C`, and `0x004D21B8`; address-based names remain
unverified. [2.2.10.10 BLE advertising neighbor boundary review](../../evidence/g2-apollo-221010-ble-adv-neighbor-boundary-review.json)

The 2.2.9.22 and 2.2.10.10 thread-manager tables both split
`thread_manager_sysstart_sync` at interior instructions and left the adjacent
kernel-start and deinit functions uncatalogued. Thumb prologues and returns
restore the three boundaries in each release, matching the established
2.2.8.4 function order. [Thread-manager cross-release boundary review](../../evidence/g2-apollo-22922-221010-thread-manager-boundary-review.json)

A FlashDB-adjacent aggregate in both 2.2.9.22 and 2.2.10.10 contains two
functions. The second prologue is at `0x0055B870` and `0x0055E118`,
respectively; both original rows crossed a terminal return and a new
prologue. [FlashDB neighbor cross-release boundary review](../../evidence/g2-apollo-22922-221010-flashdb-neighbor-boundary-review.json)

The navigation map-page function in both releases continues past its previous
maintained end to a terminal return immediately before the next function.
The corrected map-page span is 3,556 bytes in each stock image; the
2.2.9.22 row that began at `0x0055F20E` was an interior entry and is now
placed at its prologue, `0x0055F640`.
[Navigation map-page cross-release span review](../../evidence/g2-apollo-22922-221010-navigation-map-page-span-review.json)

The navigation selection motion handler in both releases also continued
past its maintained end. Its terminal return precedes the next callback
prologue at `0x005653AC` and `0x00567E5C`, respectively; the 2.2.9.22
`0x00565342` row was an interior fragment.
[Navigation motion-handler cross-release span review](../../evidence/g2-apollo-22922-221010-navigation-motion-handler-span-review.json)

Three remaining 2.2.10.10 heuristic end disagreements are truncations:
`menu_inject_event` continues past `0x00465444` to its return,
`getstr` retains trailing diagnostic strings before the next prologue,
and `TouchUpdateFirmwareCheck` continues beyond `0x0057C410`.
The maintained rows match their stock bytes.
[2.2.10.10 heuristic truncation review](../../evidence/g2-apollo-221010-heuristic-truncation-review.json)

The 2.2.10.10 conversate menu event callback likewise continues beyond the
heuristic end at `0x005CFFC2` to its return at `0x005D004E`.
[Conversate menu event span review](../../evidence/g2-apollo-221010-runtime-conversate-span-review.json)

After the boundary corrections above, the 2.2.10.10 heuristic port has
20 candidate starts absent from the maintained table. Each falls within a
stock-hashed maintained span; the local instruction and containing range
are recorded without treating the heuristic candidate as an independent
function. Further boundary review remains necessary.
[2.2.10.10 heuristic-only candidate check](../../evidence/g2-apollo-221010-heuristic-only-candidate-check.json)

The large 2.2.10.10 `evenhub_data_parser` and navigation reflash-page
handler rows retain their established entry and return. Five heuristic-only
addresses in those spans are interior code or post-return data positions;
the latter bytes still need full data typing.
[Long handler interior-candidate review](../../evidence/g2-apollo-221010-long-handler-interior-review.json)

The heuristic split of 2.2.10.10 `navigation_data_handler` at
`0x005A27A4` lands on a call inside the handler. Its return is at
`0x005A34E6`; the next maintained leaf entry is `0x005A3580` after
post-return data that can resemble Thumb instructions when decoded linearly.
[Navigation data-handler split review](../../evidence/g2-apollo-221010-navigation-data-handler-split-review.json)

Across the locked 2.2.6.10 image and five later genuine stock releases,
`translate_ui_create_gif_lang_pair_container_59d400` is one 268-byte
function. Each earlier 118-byte boundary lands on `movs r1, #7` inside
the body; the actual terminal return is at the end of the combined span.
The six stock-hashed symbol rows now use that boundary.
[Six-release translation GIF boundary review](../../evidence/g2-apollo-six-release-translate-gif-boundary-review.json)

The same six stock images each contain a 160-byte `stoll` body followed
by a distinct six-byte `strtoll` branch thunk. Earlier tables overlapped
the thunk with `stoll`, assigned the thunk a copied 166-byte size in two
releases, or omitted it. All six pairs now have separate stock-hashed rows.
[Six-release stoll/strtoll boundary review](../../evidence/g2-apollo-six-release-stoll-strtoll-boundary-review.json)

From locked 2.2.6.10 through 2.2.10.10, `float_remainder_bits` ends at
the `roundf` leaf entry after 188 bytes. Four tables had overlapping
ends, while the baseline had the correct end with a stale 212-byte size.
The five corrected rows now match their stock image bytes.
[Five-release floating-point boundary review](../../evidence/g2-apollo-five-release-float-remainder-roundf-boundary-review.json)

The five stock releases after 2.2.6.10 each have adjacent 56-byte
LittleFS NOR adapters. The first calls `norflash_quad_read` and is
`littlefs_block_read`; the second calls `g2_norflash_write_lower` and is
`littlefs_block_prog`. Their tables had omitted the second adapter and
misnamed the first; 2.2.7.14 also duplicated the first start.
[Five-release LittleFS adapter review](../../evidence/g2-apollo-five-release-littlefs-adapter-boundary-review.json)

The 2.2.7.14 table also carried four duplicate-start aliases. The box
state getter and BLE state getter have separate reviewed entries, and the
two CRC loops occupy adjacent bodies in the same order as 2.2.6.10.
The tracepoint file-size duplicate in the baseline was consolidated to
one stock body in 2.2.7.14. The table now records one row per entry in
these neighborhoods.
[2.2.7.14 duplicate-alias review](../../evidence/g2-apollo-22714-duplicate-alias-boundary-review.json)

In 2.2.8.4, the Chinese plural callbacks occupy two adjacent four-byte
leaves; the Hong Kong row had been attached to the mainland entry. The
checked-button accessors, which had duplicate identical bodies in prior
releases, share one shipped body in this release. Its table now keeps one
entry under `button_get_checked`.
[2.2.8.4 plural and button duplicate review](../../evidence/g2-apollo-2284-duplicate-plural-button-review.json)

In genuine stock 2.3.0.24, sensor-hub entry and exit wrappers are
adjacent ten-byte functions, followed by `hub_thread_entry`. The MSPI
JBD4010 pair remains at `0x005B1FF4..0x005B2050`, while a distinct A6NG
termination and expanded initialization pair begins at `0x005D8DBC`.
The symbol table now records the separate entries; the expanded A6NG
initialization name remains inferred.
[2.3.0.24 hub and A6NG alias review](../../evidence/g2-apollo-23024-hub-a6ng-alias-review.json)

The 2.3.0.24 terminal UI also has one shipped body for each of two
previously duplicated routine pairs: the four-margin/pad-all sequence
and the initial-image/indicator-offset sequence. The table retains one
row per body under the query names.
[2.3.0.24 terminal alias review](../../evidence/g2-apollo-23024-terminal-alias-review.json)

After the 2.2.7.14 and 2.2.8.4 corrections above, a fresh
adjacent-release comparison has nine generated-only starts and ten
maintained-only starts. All nineteen are classified as interior/data
heuristic candidates or verified maintained prologues. Four shared
starts have different ends because the heuristic joins functions or
truncates data tails. All 9,742 maintained spans match stock bytes;
this is a local census reconciliation, not whole-firmware coverage.
[Reviewed 2.2.8.4 symbol census](../../evidence/g2-apollo-2284-reviewed-symbol-census-delta.json)

The next stock release, 2.2.9.22, also has a separate four-byte
`ko_plural_fn` callback at `0x004629EA..0x004629EE`. Its maintained
table had omitted the entry between the Japanese and Chinese
callbacks.
[2.2.9.22 Korean plural callback review](../../evidence/g2-apollo-22922-korean-plural-boundary-review.json)

The broad 2.2.9.22 tracepoint row
`0x00485162..0x004852AE` contains three functions; a fourth
cleanup helper immediately follows through `0x004852C4`.
All four match separately returning 2.2.8.4 functions, with eight
data bytes before the next prologue.
[2.2.9.22 tracepoint boundary review](../../evidence/g2-apollo-22922-tracepoint-boundary-review.json)

The 2.2.9.22 box case-information aggregate also contains two
functions: the setter ends at `0x004BD9BA`, and the separate
eight-byte `box_detect_get_soc` runs through `0x004BD9C2`.
[2.2.9.22 box case boundary review](../../evidence/g2-apollo-22922-box-case-boundary-review.json)

Three 2.2.9.22 BLE communication helpers were absent from maintained
symbol gaps: `ble_comm_mic_fail_class` at
`0x004C78FC..0x004C7926`, `ble_comm_mic_fail_release` at
`0x004C79F2..0x004C7A08`, and `ble_comm_link_of_conn` at
`0x004C7A08..0x004C7A1E`. The adjacent function remains
unnamed pending review.
[2.2.9.22 BLE communication gap review](../../evidence/g2-apollo-22922-ble-comm-gap-review.json)

Seven 2.2.9.22 BLE diagnostic functions from
`0x004CBA08..0x004CBACC` map as moved from reviewed 2.2.8.4
functions. The first row is `ble_diag_now`; the next six were absent
from maintained symbol gaps. The changed function starting at
`0x004CBACC` remains unnamed pending review.
[2.2.9.22 BLE diagnostic prefix review](../../evidence/g2-apollo-22922-ble-diag-prefix-review.json)

The adjacent changed `0x004CBACC..0x004CBB2C` function indexes the
BLE diagnostic record and forwards its fields to the local emission
routine, matching the prior release's link-emission call pattern.
Its semantic name is inferred because the body also changed.
[2.2.9.22 BLE link-emission review](../../evidence/g2-apollo-22922-ble-diag-emit-link-review.json)

Four more 2.2.9.22 BLE diagnostic functions have reviewed moved
spans: `ble_diag_link_state` at `0x004CBB2C`, then
`ble_diag_session_begin`, `ble_diag_session_mark`, and
`ble_diag_session_report` through `0x004CBD56`. The maintained
session-begin row had been mislabeled `bleDelayedStartCback`.
[2.2.9.22 BLE diagnostic session review](../../evidence/g2-apollo-22922-ble-diag-session-review.json)

The broad 2.2.9.22 BLE HCI diagnostic row
`0x004CBD56..0x004CBFC0` has four separately returning functions.
One maps as moved; the other three changed, so their names are
inferred from adjacent-release pairing and their behavior still
needs review.
[2.2.9.22 BLE HCI boundary review](../../evidence/g2-apollo-22922-ble-diag-hci-boundary-review.json)

The following session-end aggregate at `0x004CC00C..0x004CC13E`
contains two functions. The first has a changed body and an inferred
name; the new helper at `0x004CC0AA` remains unnamed. Two moved
radio and link-state helpers occupy the adjacent omitted gaps through
`0x004CC1C0`.
[2.2.9.22 BLE radio boundary review](../../evidence/g2-apollo-22922-ble-diag-radio-boundary-review.json)

The previously omitted connection-state span at
`0x004CC214..0x004CC3A6` holds three functions mapped from
2.2.8.4: `ble_diag_link_open`, `ble_diag_link_ready`, and
`ble_diag_count_fail`. Their new stock spans and digests are
recorded separately; adjacent changed functions still need review.
[2.2.9.22 BLE connection gap review](../../evidence/g2-apollo-22922-ble-diag-connection-gap-review.json)

The adjacent changed reset-report and connection-start bodies retain
their prior BLE diagnostic call and state-update patterns. The former
had been mislabeled as a GPIO interrupt. The connection-failure
aggregate at `0x004CC3A6..0x004CC480` contains two functions,
separated by a return and new prologue at `0x004CC46C`. Their
behavioral names remain inferred pending complete semantic review.
[2.2.9.22 BLE connection change review](../../evidence/g2-apollo-22922-ble-diag-connect-change-review.json)

The next BLE diagnostic sequence restores the omitted close-class and
connection-parameter setter functions. The parameter getter at
`0x004CC64A` had been mislabeled `APP_BleAddressGet`; its indexed
load matches the prior release. The intervening changed link-close
body is mapped with inferred semantics.
[2.2.9.22 BLE close and parameter review](../../evidence/g2-apollo-22922-ble-diag-close-params-review.json)

The broad `0x004CC65A..0x004CCB24` row contains twelve separate
link, watch, security, and bond diagnostic functions. Ten map as
moved from 2.2.8.4; the changed watch-fire and watch-arm bodies keep
inferred names. Short inter-function bytes are excluded from these
spans and remain unclassified.
[2.2.9.22 BLE link, watch, and security review](../../evidence/g2-apollo-22922-ble-diag-link-watch-security-review.json)

Thirteen distinct GATT, ring-scan, and stall functions occupy
`0x004CCB24..0x004CD018`. The maintained table omitted three,
mislabeled the GATT discovery start as `appBleStart`, and grouped
others into broad rows. Twelve map to prior-release functions; the
new `0x004CCC38` body remains unnamed and changed bodies need
semantic review.
[2.2.9.22 BLE GATT and stall review](../../evidence/g2-apollo-22922-ble-diag-gatt-stall-review.json)

The 2.2.9.22 semantic state region at
`0x004B7660..0x004B76F6` contains nine separate getter, setter,
and flag helpers. Four getters read distinct consecutive RAM cells;
the maintained table had placed all four names at the first start.
The first setter gained a logging path and remains inferred.
[2.2.9.22 semantic state boundary review](../../evidence/g2-apollo-22922-semantic-state-boundary-review.json)

Nine other 2.2.9.22 addresses had competing semantic labels in the
maintained table. Their surrounding function order, RAM literals, or
direct call targets select one label at each address. The adjacent
settings runtime getter at `0x0046F296` is also identified separately.
[2.2.9.22 duplicate-alias review](../../evidence/g2-apollo-22922-duplicate-alias-review.json)

The reviewed 2.2.9.22 heuristic-port comparison now has ten
ported-only starts, nine maintained-only starts, and four shared starts
with different ends. Each difference is classified against the local
instruction or data boundary; all 9,675 maintained ranges match the
locked stock bytes. This closes that comparison, not the whole-image
code/data review or pseudocode gate.
[Reviewed 2.2.9.22 symbol census](../../evidence/g2-apollo-22922-reviewed-symbol-census-delta.json)

The same display input handler split found in 2.2.10.10 was also
present in 2.2.9.22. Its true span is `0x00444902..0x00444FEE`;
the maintained and heuristic tables had both started it inside the
body. The 2.2.9.22 table and census receipt now include this correction.
[2.2.9.22 input-event boundary review](../../evidence/g2-apollo-22922-input-event-boundary-review.json)

The next interval, `0x004CD018..0x004CD784`, contains four BLE
diagnostic functions. Stall-end was omitted from the maintained table;
the buffer-class, flush, and initialization functions were grouped
into one row. The latter three changed from 2.2.8.4, so their names
remain inferred pending full semantic review.
[2.2.9.22 BLE diagnostic flush review](../../evidence/g2-apollo-22922-ble-diag-flush-review.json)

The 2.2.9.22 `GX8002_QueryMicState` function begins at
`0x005953F4`, with a matching prologue and null-input branch to the
2.2.8.4 function. The maintained `0x00595448` start is an interior
branch. Relocated calls and literals keep the mapping inferred.
[2.2.9.22 GX8002 query entry review](../../evidence/g2-apollo-22922-gx8002-query-entry-review.json)

The 2.2.9.22 `GX8002_ReadVersion` span also extends beyond its
maintained end at `0x0059504A`, which is inside a logging path.
Its complete span is `0x00594EC8..0x005950A8`, including a data tail
before `GX8002_SwitchBFMode`.
[2.2.9.22 GX8002 version-query span review](../../evidence/g2-apollo-22922-gx8002-read-version-span-review.json)

A two-byte `BX LR` stub at `0x004CE16C` separates the following
functions. Its purpose remains unverified. The prior release's
`APP_BleAddressGet` returned a loaded pointer, so that name is not
assigned to this stub.
[2.2.9.22 two-byte stub review](../../evidence/g2-apollo-22922-two-byte-stub-review.json)

### 1.2 IAR runtime leaves and toolchain evidence

- **Assert ABI.** IAR 10.10.2 `arm/inc/c/assert.h` calls `__aeabi_assert(expression,file,line)` when `__ICCARM__` is defined. The stock three-argument assert provider (TLSF uses `0x4D09B4`) is therefore consistent with the ordinary IAR header and needs no custom override. The GNU `__assert_func` path takes four arguments. `pre-consolidation:g2/analysis/application-iar-input-search-20261010-implementation/REPORT.md`
- **Stock assert route.** The stock assertion goes through the logger and a `BKPT 0xAB` route. This differs from the print-and-abort template in the IAR vendor `assert.c`. `pre-consolidation:g2/analysis/tlsf-main-runtime-boundary-20261010-implementation/REPORT.md`
- **Local IAR 10.10.2 runtime objects.** The archives are `rt7M_tl.a` and `dl7M_tln.a`.
  - `assert.o` `.comment` reads "IAR 10.10.2.628/LNX, Cortex-M3, normal DLIB, -Oh, -ropi". These are runtime-object facts, not application flags.
  - `ABImemcpy.o` provides `memcpy`/`memcpy4`/`memcpy8`.
  - GNU ld cannot link IAR objects: it rejects `R_ARM_THM_JUMP6` as truncated.
  - 10.10.2 cannot confirm the 9.60.2 candidate.

  `pre-consolidation:g2/analysis/tlsf-main-runtime-boundary-20261010-implementation/REPORT.md`
- **IAR 10.10.2 container.** The base archive (SHA `b4fe2e43…`, Build Tools 10.10.2.27058) was installed in a container. Compiling fails with `LMSC2143` (license/bearer token required). No object was produced. `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/TOOLING-INSTALL-RESULT.md`
- **Ten reconstructed IAR runtime leaves.** Ten small IAR runtime bodies (388 B total) were rebuilt in C: strcat, isxdigit, scanner unget, an output context, zero-init and others. The recovered contract:
  - Scanner state is context +0, consumed +12, width +16.
  - The output context is +8, with count at +44.
  - `_UngetN` decrements `consumed` even at EOF.
  - No compiled body matched stock bytes.

  `pre-consolidation:g2/analysis/iar-runtime-c-candidates-20261010-sol/REPORT.md`
- **Copy routines.**
  - The `memcpy` span is `0x439BE4..0x439C8A`: 166 B, made of 104 instruction bytes and 62 gap bytes.
  - The aligned interior entry is `0x439C04`, used as the copy provider.
  - `memmove` is at `0x439710..0x4397A6`.

  `pre-consolidation:g2/analysis/tlsf-main-source-comparison-20261010-implementation/REPORT.md`, `pre-consolidation:g2/analysis/apollo-lz4-source-discriminator-20261009T211300Z/pseudocode.md`
- **No application project inputs.** No authenticated application IAR project or ICF (`s200.ewp`, `s200.icf`, `s200_ap510b_iar_git`) exists locally or in SDK 5.2. Neither does an assert override. `pre-consolidation:g2/analysis/application-iar-input-search-20261010-implementation/REPORT.md`
- **SDK 5.2 GNU recipe and linker script.**
  - Executable MRAM starts at `0x00410000`. ITCM has VMA 0 with an MRAM LMA. Data starts at `0x20000000`.
  - Stack and heap markers are at `0x2007D000`/`0x2007C000`. The NOLOAD shared region is at `0x20080000`.
  - The recipe sets `FABI=hard`. Objects built with the soft VFP-args ABI refuse to link.
  - IAR section names are `.intvec/.textrw/SHARED_RW/RESOURCE_TABLE`. GNU uses `.isr_vector/.itcm_text/.shared/.resource_table`.
  - The stock IAR scatter loader is at `0x005E42B4`.

  `pre-consolidation:g2/analysis/sdk-runtime-link-20261010-implementation/REPORT.md`

#### Display reply listener literal-pool alignment

All ten archived Apollo app images have a two-byte zero halfword between
the terminal return of `SlaveDispalyCommandReplyListener` and its
word-aligned literal pool. For locked 2.2.6.10 this is runtime
`[0x45B0F2, 0x45B0F4)`, headerless offsets `[143602, 143604)`, and
wrapped payload offsets `[143634, 143636)`.

The scans found no references to the halfword in the instruction forms
and stored address words they checked. The ten releases support a padding
candidate for the two coverage rows. Computed references, independent
review, and G1 remain open.
[Release evidence](../../evidence/g2-apollo-main-tail-alignment-by-release.json)

### 1.3 Interrupt-masking disciplines (do not interchange)

| Provider | Stock | Behaviour | Src |
|---|---|---|---|
| Ambiq `am_hal_interrupt_master_disable` | `0x473940` (8 B `eff3108072b67047`: `MRS r0,PRIMASK; CPSID i; BX LR`) | Saves and restores PRIMASK. The public GCC body compiles to the identical 8 bytes. | `pre-consolidation:g2/analysis/ambiq-critical-2026-10-05/REPORT.md` |
| FreeRTOS `ulSetInterruptMask` / clear | `0x5FA0A4` (22 B) / `0x5FA0BA` (14 B) | Saves BASEPRI, writes `0x30`, then DSB/ISB. Restores the saved value. This is **not** a diagnostic routine; older reports said it was. | `pre-consolidation:g2/analysis/timer-queue-wsf-2026-10-05/REPORT.md` |
| FreeRTOS task critical enter / exit | `0x4420D0` (24 B) / `0x4420E8` (44 B), literal `0x442210` | Sets BASEPRI `0x30` and uses a u32 nesting count at `0x2000309C`. The outermost exit **clears** BASEPRI to 0 and does not restore it. | `pre-consolidation:g2/analysis/timer-daemon-wsf-2026-10-05/REPORT.md` |
| WSF `WsfCsEnter` / `WsfCsExit` | `0x52B8A4` / `0x52B8B6` (18 B each) | u8 nesting at `0x20075045`. CPSID runs only at depth 0; CPSIE runs when depth returns to 0. Does **not** restore the prior PRIMASK. | `pre-consolidation:g2/analysis/wsf-radio-handoff-2026-10-05/REPORT.md` |

---

## 2. Ambiq HAL (AmbiqSuite 5.1.0 lineage) in main

### 2.1 GPIO

GPIO base is `0x40010000`. `PINCFG[224]` is at `+4·pin`, and `PADKEY` is at `+0x400` (key `0x73`). Each register family below is seven words:

| Family | RD | WT | WTS | WTC | EN | ENS | ENC |
|---|---|---|---|---|---|---|---|
| Offset | `0x404` | `0x420` | `0x43C` | `0x458` | `0x474` | `0x490` | `0x4AC` |

Source: `pre-consolidation:g2/analysis/ambiq-gpio-board-2026-10-05/pseudocode.md`. An earlier model placed EN/WTS/WTC after WT; that was wrong.

| Function | Stock | Contract | Src |
|---|---|---|---|
| `am_hal_gpio_pinconfig_get` | `0x480EEE` (30 B) | Pin ≥ 224 returns 5. A NULL output returns 6. The pin check takes precedence. | `pre-consolidation:g2/analysis/ambiq-gpio-config-2026-10-05/REPORT.md` |
| `am_hal_gpio_pinconfig` | `0x480F0C` (126 B) | Two 7-word bitmaps mark extended-drive pads and normal pads that support extra drive. The table has holes: pin 106 is **not** in the extended table. Normal pads: drive bits 10–11 values 2/3 need the capability; bit 12 is slew. Extended pads accept pull 0/1/6 only. Writes run save PRIMASK → `CPSID` → `PADKEY=0x73` → `PINCFG=raw` → `PADKEY=0` (cleared, not restored) → restore. Rejects return 5 or 7 with no MMIO. | same |
| `am_hal_gpio_state_write` | `0x480FD6` (218 B) | The operation is truncated to a byte (UXTB). Ops 0..5 are clear, set, toggle, output-disable, output-enable, enable-toggle. Unknown ops return 0 with no MMIO. There is **no pin range check**: bank = `(pin>>5)&7`, so bank 7 aliases the next register family and pin 256 wraps to 0. Only the toggles take PRIMASK. Always returns 0. | `pre-consolidation:g2/analysis/ambiq-gpio-board-2026-10-05/REPORT.md` |
| `am_hal_gpio_interrupt_control` | `0x4810B0` | NULL or op > 3 returns 6. Pin > 223 returns 5. Op 0/1 changes one bit; op 2/3 applies a 7-bank mask, a 28-byte input reread for each channel. The channel is **not validated**: an invalid channel hits ch0 for single-bit ops and both channels for mask ops. Updates EN with PRIMASK held. Pin-index helper is 22 B. | `pre-consolidation:g2/analysis/radio-gpio-control-2026-10-05/REPORT.md` |
| `am_hal_gpio_interrupt_irq_status_get` | `0x481574` (126 B) | Reads raw status, or status AND EN, under PRIMASK. | `pre-consolidation:g2/analysis/ambiq-gpio-irq-2026-10-05/REPORT.md` |
| `am_hal_gpio_interrupt_irq_clear` | `0x4815F2` (58 B) | One write to CLR with no wait. An invalid IRQ returns 6. | same |
| `am_hal_gpio_interrupt_register` | `0x48162C` (154 B) | Channel 0, 1 or both. Publishes the callback **then** the argument, with no lock and no pin check. | same |
| `am_hal_gpio_interrupt_service` | `0x4816C6` (116 B) | Dispatches set bits in ascending order and reads table slots live, so a callback can change a later slot. A missing callback returns 7 and processing continues. Six bytes after the guard are unreachable. | same |

- **GPIO IRQ map.**
  - IRQs 56..62 and 125..131 select seven banks per channel.
  - EN/STAT/CLR start at `0x40010530/534/538`, with bank stride `0x10` and channel stride `0x70`. IRQ59 maps to `0x40010560/564/568`.
  - The callback and argument tables are 14×32 words at `0x20068228` and `0x20068928`.

  `pre-consolidation:g2/analysis/ambiq-gpio-irq-2026-10-05/REPORT.md`
- **`GPIO0_607F_IRQHandler` `0x4B80BE`.**
  - It takes a seven-word all-bank snapshot that it never uses (helper `0x4812F6`).
  - It then gets the **raw** IRQ59 status, clears it, and runs service. Return codes are ignored.
  - A pending bit therefore dispatches even when EN is 0.

  `pre-consolidation:g2/analysis/radio-gpio-consumer-2026-10-05/REPORT.md`
- **Board consumers.**
  - **Display power helper `0x592C78`** (named `jbd4010_configure_gpio_pins`, inferred). It configures pin 143 if revision < 3, pin 128 if revision < 4, and pin 142 always, each with raw config `0x183` (from `0x78EE40`). `pre-consolidation:g2/analysis/ambiq-gpio-config-2026-10-05/REPORT.md`
  - **Flash setup `0x46FB0C`.** It saves pin 103's config with the getter (call at `0x46FD10`) before MSPI operations. `pre-consolidation:g2/analysis/ambiq-gpio-config-2026-10-05/REPORT.md`

### 2.2 MSPI

- **Bases and handle.**
  - MSPI0/1/2 are at `0x40060000/0x40061000/0x40062000` (stride `0x1000`).
  - Handle magic is `0xBEBEBE`; bit 24 means initialized and bit 25 enabled. An invalid handle returns 2 before any MMIO.

  `pre-consolidation:g2/analysis/ambiq-mspi-cycle-2026-10-05/upstream/REPORT.md`
- **Interrupt helpers.**
  - Enable and disable read-modify-write `INTEN` (+0x200) with no lock.
  - Status reads `INTSTAT` (+0x204), optionally ANDed with INTEN.
  - Clear writes `INTCLR` (+0x208) and then **must** read INTSTAT back.
  - The NOR and display ISRs use raw status: clear, then service.
  - The async NOR write path clears and enables mask `0x1A80` (DERR/CQUPD/CQERR/SCRERR).

  `pre-consolidation:g2/analysis/ambiq-mspi-cycle-2026-10-05/REPORT.md`
- **Interrupt-clear copies.**
  - The main copy is at `[0x4C23DE,0x4C240E)`.
  - In the bootloader:
    - interrupt enable/disable/status_get: `[0x426450,0x42647C)`, `[0x426484,0x4264B0)`, `[0x4264BA,0x4264F6)`
    - clear: `[0x426506,0x426536)`
  - The original decompiler missed the bootloader clear's read-back.

  `pre-consolidation:g2/analysis/ambiq-mspi-cycle-2026-10-05/upstream/REPORT.md`, `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/SDK-SETUP-AND-SOURCE-PROGRESS.md`
- **Stock sparse MSPI state.** Fields are TCB address slot +0x18, CQ count +0x20, HP count +0x840 and XIP delay +0x8CC. This layout differs from the public SDK. The global module state array is at `0x200523D8` with stride `0x8D0`; the CQ slot is at +0x828. `pre-consolidation:g2/analysis/ambiq-mspi-lifecycle-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/ambiq-cmdq-disable-2026-10-05/REPORT.md`
- **`am_hal_mspi_disable` (118 B).**
  - Invalid handle returns 2; already disabled returns 0.
  - Nonzero CQ or HP counts return 3.
  - If the TCB slot is set, it calls CQ-disable (error propagated), then CQ-term, then clears enable.
  - DEV0XIP bit 0 selects the delay call.

  `pre-consolidation:g2/analysis/ambiq-mspi-lifecycle-2026-10-05/REPORT.md`
- **`am_hal_mspi_deinitialize` (56 B).** It ignores disable errors, clears init and the module index, and returns 0 even when busy (the enable bit and pending counts stay). Success is **not** a drain guarantee. `pre-consolidation:g2/analysis/ambiq-mspi-lifecycle-2026-10-05/REPORT.md`
- **Consumers.**
  - NOR and display reconfigure `0x470D7C` and `0x59C876` gate on disable.
  - JBD4010 power-off `0x593200` calls disable at `0x59326A`.
  - Init-error cleanup `0x46FB0C` calls deinitialize at `0x46FC20`, `0x46FC96` and `0x46FCF6`.

  `pre-consolidation:g2/analysis/ambiq-mspi-lifecycle-2026-10-05/REPORT.md`
- **CMDQ.**
  - `am_hal_cmdq_disable` `0x538E8C` (66 B): validates; is a no-op if already disabled; otherwise clears CQEN and the enable bit. It does not wait or free.
  - `am_hal_cmdq_term` `0x53909A` (98 B): refreshes indices. When not forced, it rejects cur ≠ end. It then clears init, CQEN and the pause mask. Force skips only the busy check. It does not drain or free.
  - `update_indices` `0x538D18` (64 B): uses the hardware index low byte plus an epoch, subtracts 256 on wrap, refreshes the head, and restores PRIMASK.
  - MSPI wrappers: `mspi_cq_disable` `0x4BFD62` (12 B, caller-local slot +0x828); `mspi_cq_term` `0x4BFC86` (58 B, global module slot, forced term, status ignored, slot cleared, returns 0).

  `pre-consolidation:g2/analysis/ambiq-cmdq-disable-2026-10-05/REPORT.md`

### 2.3 IOM (stock behaviour predates SDK 5.2)

- **Base and island.** Register base is `0x40050000 + module·0x1000` (module 0..7, from handle +4). The handle is valid when `(prefix & 0x01FFFFFF) == 0x01123456`; bit 24 means initialized and bit 25 enabled. The code island is `[0x55BCE8,0x55D280)`. `pre-consolidation:g2/analysis/iom-queue-offset-stock-binding-20261009-implementation/REPORT.md`

| Function | Stock | Notes | Src |
|---|---|---|---|
| `validate_transaction` | `0x55C1E0` (166 B) | `(h, txn, bBlocking)`. Only when not blocking does it check pause byte txn+36 (`&0xE0`) and status word txn+40 (`&0x00E0E0E0`). Both known callers pass blocking = 1. | `pre-consolidation:g2/analysis/iom-queue-offset-stock-binding-20261009-implementation/REPORT.md` |
| Ordinary blocking transfer | `0x55CC1C..0x55CF2E` (786 B) | Saves and disables INTEN, polls the FIFO, then restores INTEN at `0x55CE2C`. Earlier work mislabelled it nonblocking. | same |
| Blocking SPI full-duplex | `0x55CF40..0x55D246` (774 B) | Direction == 2. FULLDUP is set in MSPICFG (+0x280), CMD is at +0x120, FIFO polling. Restores INTEN and clears FULLDUP. | `pre-consolidation:g2/analysis/iom-fdnb-stock-lineage-20261009-implementation/REPORT.md` |
| Interrupt service | `0x55C558..0x55C7E0` (648 B) | Tests byte handle+`0x83C` (`bHP`) first. There is **no** FDNB-active dispatch (SDK 5.2 and public `ef488e3b` add one). Interrupt accumulator is at handle+24. | same |
| Configure (I2C) | `0x55CA94..0x55CC10` (380 B) | Writes MI2CCFG at +0x2C0. Unsupported rate returns 6, unsupported mode 5, module ≥ 8 rejected. | `pre-consolidation:g2/analysis/iom-strdis-stock-binding-20261009-implementation/REPORT.md` |

- **I2C rate table.** Stock keeps STRDIS (bit 24) = 0, the old behaviour. SDK 5.2 defaults it to 1.

| Rate | MI2CCFG | CLKCFG |
|---|---|---|
| 100 kHz | `0x3F070` | `0x773B2301` |
| 400 kHz | `0x3F270` | `0x1D0E2301` |
| 1 MHz (≈860 kHz) | `0x23040` | `0x0B052301` |

  `pre-consolidation:g2/analysis/iom-strdis-stock-binding-20261009-implementation/REPORT.md`
- **Transaction struct (stock, old/public layout, 48 B).** Fields are byte count +16, direction byte +20, TX pointer +24, RX pointer +28, continue byte +32, pause +36 and status +40. SDK 5.2 inserts `eFdnbMode` before pause; with 4-byte enums that moves pause/status to +40/+44, so stock is not that layout. `pre-consolidation:g2/analysis/iom-queue-offset-stock-binding-20261009-implementation/REPORT.md`
- **App transaction producer `0x52DF50..0x52E058`.** It runs a 2-byte full-duplex transfer (TX at sp+4, RX at sp) on the radio transport's HAL handle, which `0x55CF40` consumes. `pre-consolidation:g2/analysis/iom-queue-offset-stock-binding-20261009-implementation/REPORT.md`
- **IOM source lineage.**
  - `5efc0228` has no FDNB.
  - Public `ef488e3b1fb1d612d61862595edd203ee9f6ca37` (dated 2026-05-12) has a TX-DMA/RX-IRQ FDNB C implementation, but its header is unchanged (SHA `86135b68…`).
  - SDK 5.2.0 adds selectable direction and `eFdnbMode`.

  `pre-consolidation:g2/analysis/spi-fdnb-sdk-provenance-2026-10-09-source-track/REPORT.md`
- **SDK 5.2 FDNB contract (reference only; not in stock).**
  - `eFdnbMode = 0` is RX DMA/TX IRQ.
  - A start returning SUCCESS means scheduled, not complete.
  - Finish clears state and restores INTEN/DMATRIGEN before calling the callback.

  `pre-consolidation:g2/analysis/spi-fdnb-sdk-provenance-2026-10-09-source-track/REPORT.md`

### 2.4 Power domains, polling and delay

- **Domain lookup `0x47EF18`.** NULL output or domain ≥ 34 returns 6. Otherwise it copies a 16-byte record `{enable_reg, enable_mask, status_reg, status_mask}` from table `0x6BECB0..0x6BEED0` (literal `0x47F944`) with memcpy `0x439C04`. `pre-consolidation:g2/analysis/power-domain-descriptor-2026-10-06/pseudocode.md`
- **IOM domain mapping.** IOM modules 0..7 map to domains 3..10. Enable masks are bits 1..8 of `0x40021004`. Status at `0x40021008` is **shared by group**: IOM0–3 use mask `0x1E` and IOM4–7 use `0x1E0`. The poll waits until the masked value ≠ the whole mask. `pre-consolidation:g2/analysis/power-domain-descriptor-2026-10-06/REPORT.md`
- **Physical provider `0x47F7AE`.**
  - It calls the lookup and pre-wrapper `0x48032C`.
  - With PRIMASK held, it clears the enable mask.
  - It consults `0x47F6F2`, polls, then calls post-wrapper `0x480342`.
  - Domain 29 has its own path.
  - A second provider is `0x4C4530(4, domain)`.

  `pre-consolidation:g2/analysis/radio-iom-power-prepare-2026-10-05/external-boundary.md`
- **Poll helper `0x480826`.** A nonzero 5th argument (byte) waits for equality; zero waits for inequality. Budget N allows at most N `delay(1)` calls. The general path uses budget 5. `pre-consolidation:g2/analysis/radio-iom-power-prepare-2026-10-05/external-boundary.md`
- **Power callbacks.**
  - The table at `0x20073270` (0x3C B) is zeroed by startup `0x480434`.
  - Selection reads CHIPID `0x4002000C` and revision word `0x200001E8`.
  - One branch (`0x48064A..0x480650`) installs pre `0x5A07E6` and post `0x5A07F0`. The post callback may call `0x5A001C`.

  `pre-consolidation:g2/analysis/radio-iom-power-prepare-2026-10-05/external-boundary.md`
- **Delay `0x4807A0..0x4807F0` (80 B).**
  - Literals: 250.0f, 96.0f, and the perf register `0x40021000`. Bits [4:3] == 2 selects HP.
  - It converts u32 to f32, uses 5 fractional fixed-point bits, does HP multiply/divide, truncates, and adjusts by 15 (LP) or 24 (HP).
  - If count > adjustment it branches to the ITCM `0x40` loop; otherwise it returns.
  - It **differs from SDK 5.2** (integer `83us+(us+1)/3`, adjustment 25). Examples: HP, 1 µs gives 59 in stock vs 58 in SDK. LP, 16,777,217 µs gives 536,870,897 vs 536,870,929.

  `pre-consolidation:g2/analysis/delay-sdk52-independent-receipt-review-20261009-implementation/REPORT.md`

### 2.5 RTC (`am_hal_rtc_time_set`; functionally identical in `5efc0228` and SDK 5.2)

- **Bodies.** The setter is at `[0x4D3ADC,0x4D3B9A)` (190 B; the same hash was seen relocated at `0x4E4918` in another release). The validator is at `[0x4D3A58,0x4D3ACC)` and dec→BCD at `[0x4D3A38,0x4D3A58)`. Registers: control `0x40004800` (WRTC bit 0), CTRLOW `0x40004820`, CTRUP `0x40004824`. `pre-consolidation:g2/analysis/rtc-setter-boundaries-20261009-implementation/REPORT.md`
- **Input.** Ten u32 words:

| Offset | Field | Notes |
|---|---|---|
| +0 | read-error | ignored |
| +4 | weekday | validated 0..6 |
| +8 | century | low bit only, CTRUP bit 28, not validated |
| +12 | year | |
| +16 | month | |
| +20 | day | |
| +24 | hour | |
| +28 | minute | |
| +32 | second | |
| +36 | hundredths | |

  `pre-consolidation:g2/analysis/rtc-setter-boundaries-20261009-implementation/OWNER-CONTRACT.md`
- **Packing.**
  - CTRLOW: hour `<<24 &0x3F`, minute `<<16 &0x7F`, second `<<8 &0x7F`, hundredths `&0xFF`.
  - CTRUP: weekday `<<24 &7`, year `<<16 &0xFF`, month `<<8 &0x1F`, day `&0x3F`.

  same
- **Quirks.**
  - Year 100 is accepted and BCD-encodes to `0xA0`.
  - There is no Gregorian check, so 31 February passes.
  - Write order is ctrl `|=1`, CTRLOW, CTRUP, ctrl `&=~1`. Invalid input returns 1 with no MMIO.

  same

### 2.6 Cache maintenance (CMSIS SCB style; MIT reconstruction, not attributed)

- **Bodies.** Invalidate / clean+invalidate is at `0x475014..0x47510E` (250 B). Clean is at `0x47510E..0x475194` (134 B). The range argument is `{u32 addr; s32 len}`. `pre-consolidation:g2/analysis/cache-maintenance-2026-10-06/pseudocode.md`
- **Behaviour.**
  - If CCR (`0xE000ED14`) bit 16 is clear: DSB, ISB, return 0.
  - A NULL range means whole cache: CSSELR `0xE000ED84`=0, then CCSIDR `0xE000ED80`, set mask `0x3FE0`, way `<<30`.
  - A range uses 32-byte steps. The unaligned raw address is written and `len += addr&31`.
  - A non-positive length still loads both words, then returns.

  same
- **Operation registers.**

| Operation | Whole | Range |
|---|---|---|
| Invalidate (flag low byte 0) | `0xE000EF60` | `0xE000EF5C` |
| Clean+invalidate (flag low byte ≠ 0) | `0xE000EF74` | `0xE000EF70` |
| Clean | `0xE000EF6C` | `0xE000EF68` |

  same
- **Consumers.**
  - **Display write `0x59CCDC`.** It reads buffer +0x14 and length +0x0C and calls clean at `0x59CD10`. It builds the transfer with `0x59CAFC`, then calls blocking MSPI `0x4C2098` at `0x59CD26`.
  - **Audio inactive DMA buffer `0x57A7E0`.** It starts from template `0x78D474` `{0,3200}`, queries the buffer with `0x590B6C`, then invalidates (flag 0) at `0x57A800`.

  same

---

## 3. FreeRTOS kernel (V10.5.1 + CMSIS-RTOS2) in main

### 3.1 Globals

| Address | Object |
|---|---|
| `0x20074A20` | `pxCurrentTCB` |
| `0x20074A24` / `0x20074A28` | `pxDelayedTaskList` / `pxOverflowDelayedTaskList` |
| `0x20074A30` | `uxCurrentNumberOfTasks` |
| `0x20074A34` | `xTickCount` (literal `0x4557AC`) |
| `0x20074A38` | `uxTopReadyPriority` |
| `0x20074A3C` | `xSchedulerRunning` |
| `0x20074A40` | `xPendedTicks` |
| `0x20074A44` | `xYieldPending` |
| `0x20074A48` | `xNumOfOverflows` |
| `0x20074A50` | `xNextTaskUnblockTime` |
| `0x20074A58` | `uxSchedulerSuspended` |
| `0x20073D24` | `xPendingReadyList` |
| `0x2006A49C` | `pxReadyTasksLists[]` |
| `0x20074AB0` | timer command queue handle (literal `0x47EB6C`) |

Sources: `pre-consolidation:g2/analysis/rtos-tick-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/rtos-resume-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/kernel-tick-candidate-20261010/REPORT.md`.

### 3.2 Functions

| Function | Stock | Notes |
|---|---|---|
| `vTaskSuspendAll` / `xTaskResumeAll` | `0x454D7C` (12) / `0x454DCC` (306) | 11 direct callers each |
| `xTaskIncrementTick` | `0x45504C` (338) | SysTick vector slot 15 (`0x43803C`) → wrapper `0x442114`, which masks, ticks and pends PendSV if the tick returns true |
| `xTaskRemoveFromEventList` | `0x455370` (246) | Called at `0x4419F4` (ISR send) and `0x441C10` (receive) |
| `prvResetNextTaskUnblockTime` / `uxTaskGetNumberOfTasks` | `0x455876` (38) / `0x454F10` (6) | |
| `xTaskGetTickCount` / `…FromISR` | `0x454EFE..06` / `0x454F06..10` | Both return the same word |
| `xTaskGetSchedulerState` | `0x4558A4..C4` | 1 = not started, 2 = running, 0 = suspended |
| CMSIS `IS_IRQ` / `osKernelGetTickCount` | `0x44900E..3C` / `0x4490CC..E2` | IRQ if IPSR ≠ 0, or state ≠ 1 and (PRIMASK or BASEPRI) ≠ 0 |
| `portYIELD` | `0x4420BC` (18) | ICSR = `0x10000000`, then DSB/ISB |
| `xQueueGenericSendFromISR` / `prvCopyDataToQueue` | `0x441952` (240) / `0x441ED8` (134) | |
| `xQueueReceive` / `prvCopyDataFromQueue` | `0x441B0A` (314) / `0x441F5E` (42) | |
| `xTimerPendFunctionCallFromISR` | `0x47EB4A` | |
| `xEventGroupSetBits` / `vEventGroupSetBitsCallback` / `xEventGroupSetBitsFromISR` | `0x47ED76` (168) / `0x47EE1E` / `0x47EE4A` | |
| Timer task loop / command processor | `0x47E878` / `0x47E97A` (278) | The processor was missing from the old Ghidra census. |

Sources: `pre-consolidation:g2/analysis/rtos-resume-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/rtos-tick-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/rtos-ready-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/kernel-tick-candidate-20261010/REPORT.md`, `pre-consolidation:g2/analysis/timer-queue-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/event-group-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/timer-daemon-wsf-2026-10-05/REPORT.md`.

### 3.3 Layouts and semantics

- **Queue_t.**

| Offset | Field |
|---|---|
| +0 | head |
| +4 | write |
| +8 | tail |
| +12 | read |
| +16 | `xTasksWaitingToSend` |
| +36 | `xTasksWaitingToReceive` |
| +56 | `uxMessagesWaiting` |
| +60 | `uxLength` |
| +64 | `uxItemSize` |
| +68 | `cRxLock` |
| +69 | `cTxLock` |

  The configured size is 80 B. A list is 20 B. TCB fields used: state item +4, event item +24, priority +44. `pre-consolidation:g2/analysis/timer-queue-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/rtos-ready-wsf-2026-10-05/REPORT.md`
- **Timer daemon dispatch.** A deferred ISR command is a 16-byte `{-2, callback 0x47EE1F, EventGroupHandle_t (borrowed), bits}`. The daemon calls **any negative** command ID as `callback(stack+8, stack+12)`; it does not check for −2. Positive IDs start at `0x47E9B8`. The queue slot is freed before the callback runs, so the event-group pointer must stay valid until the callback completes. `pre-consolidation:g2/analysis/timer-daemon-wsf-2026-10-05/REPORT.md`
- **Event group.** Cell `0x20074EF0` holds an **EventGroupHandle_t**, not a task-notification target. SetBits ORs the low 24 bits. A woken waiter receives the pre-clear bits | `0x02000000`. The WSF wait call is `xEventGroupWaitBits(h,1,clear=1,all=0,portMAX_DELAY)`. `pre-consolidation:g2/analysis/event-group-wsf-2026-10-05/REPORT.md`
- **Ready-list insertion.** It inserts before the current index. During `xTaskResumeAll`, an equal-or-higher priority sets yield-pending. While suspended, removed tasks go to pending-ready. `pre-consolidation:g2/analysis/rtos-ready-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/rtos-resume-wsf-2026-10-05/REPORT.md`

---

## 4. Cordio WSF (Ambiq port, stock layout)

- **WSF OS control block `0x20073230` (64 B).** This layout is **not** public WSF (16 handlers, 16-bit events).

| Offset | Field |
|---|---|
| +0 | 10 handler pointers |
| +0x28 | 10 byte event masks |
| +0x32 | padding |
| +0x34 / +0x38 | message queue |
| +0x3C | task flags |
| +0x3D | handler count |

  `pre-consolidation:g2/analysis/wsf-radio-handoff-2026-10-05/REPORT.md`

| Function | Stock | Behaviour |
|---|---|---|
| OS wake select | `0x52B8D8` (70) | Reads `0x20074EF0` and does nothing if it is 0. In ISR context it calls SetBitsFromISR(h,1,&woken) and pends PendSV only if status && woken. In task context it calls SetBits(h,1), then PendSV plus DSB/ISB. |
| `WsfSetEvent` | `0x52B91E` (64) | Uses `handlerId & 15` with **no validation**: IDs 10/11 hit padding, 12..15 overwrite the queue head, and 23 aliases 7. The mask is truncated to 8 bits and task flags get `|= 4`. Events coalesce. |
| `WsfTaskSetReady` / ready-to-sleep | `0x52B95E` (30) / `0x52B99E` (20) | |
| `wsfOsDispatcher` | `0x52B9D0` (232) | Messages are handled first and freed afterwards. Timer messages are not freed. Events run in ascending ID and are cleared before the call. An event whose handler is NULL stays pending. |
| `WsfQueueDeq` / `WsfMsgDeq` / `WsfMsgFree` | `0x538C4A` (36) / `0x4BF9EC` (20) / `0x4BF9B0` (10) | `WsfMsgFree` subtracts the hidden header. |
| `WsfBufFree` | `0x5304D4..0x530512` (62) | Pool table pointer cell `0x20074EEC`, pool count byte `0x20075044`, freed marker `0xFAABD00D`, 12-B descriptors. It picks the highest pool whose start ≤ ptr, with **no upper-bound check**. |
| `WsfTimerStop` / `wsfTimerRemove` / `WsfQueueRemove` | `0x52A4D2` / `0x52A3FC` / `0x538CC8` | Timer queue head is `0x200741B0`; the started byte is at +13. Stop unlinks and clears the flag but does not free. |
| `WsfTrace` wrapper | `0x52A63C..0x52A672` (54) | Formats into a 1024-B stack buffer with `0x473036`, prints with `0x4733EE`, and calls `WsfAssert` `0x569A44` (line 137, file literal `0x6DF094`) if len ≥ 1024. Newline literal is `0x52A674`. |

Sources: `pre-consolidation:g2/analysis/wsf-radio-handoff-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/timer-queue-wsf-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/wsf-queue-candidate-20261010/REPORT.md`, `pre-consolidation:g2/analysis/wsf-buffer-candidate-20261010/REPORT.md`, `pre-consolidation:g2/analysis/radio-timer-stop-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/wsf-trace-candidate-20261010/REPORT.md`.

---

## 5. Cordio BLE host: lineage and layouts

**Lineage.** Stock behaves like the **AmbiqSuite SDK 5.2 Cordio sources**, not public r20.05c. The exact producing revision is unknown, and the modified source has no public upstream. Apache SDK copies and hashes:

| File | SHA-256 prefix |
|---|---|
| `attc_proc.c` | `90cf6edc…` |
| SDK `l2c_main.c` | `16de4356…` |
| public r20.05c `l2c_main.c` | `b76edc13…` |
| SDK `sec_main.c` | `46ddb191…` |
| public `sec_main.c` | `60e8cfd6…` |

Sources: `pre-consolidation:g2/analysis/cordio-att-guard-binding-20261009-implementation/REPORT.md`, `pre-consolidation:g2/analysis/cordio-signaling-length-ninecase-20261009-implementation/REPORT.md`, `pre-consolidation:g2/analysis/sec-hardware-error-cleanup-20261010-implementation/REPORT.md`.

| Discriminator | Stock (= SDK 5.2) | r20.05c | Src |
|---|---|---|---|
| `l2cRxSignalingPkt` `[0x53076E,0x5308E6)` (376 B) | `UXTH len`; `len < 4` returns **before** `DmConnIdByHandle` `0x4B6E96` | no guard | `pre-consolidation:g2/analysis/cordio-signaling-ninecase-review-20261009-source-track/REVIEW.md` |
| `attcProcRsp` `[0x4B5448,0x4B557A)` (306 B) | method ≥ 18 exits; NULL processor skipped (table `0x700964`, method 10 NULL, method 9 = `0x4B53DC`); min-PDU table `0x785270` = `05 03 02 01 02 01 01 01 02 01 03 05 01`; `WsfTimerStop(CCB+24)` runs **before** the length check | no guards | `pre-consolidation:g2/analysis/cordio-att-guard-binding-20261009-implementation/REPORT.md` |
| ATT `onDeck` indexing | `onDeck[connId-1]`: stock arithmetic `G+384+12·connId` equals `G+396+12·(connId−1)` | `onDeck[connId]` | `pre-consolidation:g2/analysis/cordio-att-ondeck-threecase-20261009-source-track/REPORT.md` |
| `secHciCback` `[0x536234,0x536324)` (240 B), HW-error event 20 | Drains the pubKey (+40 `0x20072CE0`), DH-key (+48 `0x20072CE8`) and AES (+32 `0x20072CD8`) queues **in that order** and frees each with no callbacks. `secCb` is at `0x20072CB8`. | ignores event | `pre-consolidation:g2/analysis/sec-hardware-error-cleanup-20261010-implementation/REPORT.md` |
| `smp_main.c` | Has the stale-AES queue cleanup | absent | `pre-consolidation:g2/analysis/cordio-sdk520-parser-lead-2026-10-09-source-track/REPORT.md` |

- **ATT client.**
  - `attcCb` is at `0x2006F904` and `attCb` at `0x200610AC`.
  - The CCB is 44 B: main pointer +0; outstanding message +4 (event +6, status +7, pPkt +8, handle +12); timer +24; slot +40; connId +41.
  - There are 3 connections × 3 bearers, with connection stride 132. The queue sits at G+396 (3×12 B); `pSign` is at +432 and `autoCnf` at +436.
  - The initializer is `[0x531B1C,0x531B90)`. Packet free is `0x531AC0` and request setup `0x531160`.

  `pre-consolidation:g2/analysis/cordio-att-ondeck-review-20261009-implementation/REPORT.md`
- **L2CAP ACL path.**
  - `l2cHciAclCback` is `0x5308E6..0x530A9C`. It masks the handle at +0 to 12 bits and reads the HCI length at +2; if that length is < 4 the payload length is 0.
  - It requires HCI len == L2CAP len + 4 (32-bit compare, so payload ≤ 65531) and reads the CID at +6.
  - CID 5 dispatches through control block +8 with `(handle, payload_len, original packet ptr)`. It then **always** calls `WsfMsgFree` `0x4BF9B0` at the join point `0x530A94`.
  - The L2C control block is `0x200737D8` (literal `0x530B90`): +0 ATT, +4 SMP, +8 signaling (`0x53076F`), +24 master signaling, +28 slave signaling, +32 other. The ACL callback is `0x5308E7`.
  - `DmConnRole` is `0x4B73C4`.

  `pre-consolidation:g2/analysis/cordio-sdk520-parser-lead-2026-10-09-source-track/CALLER-AND-FIXTURE-CONTRACT.md`
- **SMP.**
  - **`SmpHandler`** is `0x537D0C..0x537E9E` (402 B; 24 BLs to 11 providers). The r1 message has event/status at +2/+3 and a plaintext word at +8. The byte at +2 is compared with `0x20`, `0x1C` and `0x0B`. It handles CMAC cleanup and current/stale AES selection. `pre-consolidation:g2/analysis/smp-dispatch-candidate-20261010/REPORT.md`, `pre-consolidation:g2/analysis/ghidra-mcp-depth-20261010-daybreak/REPORT.md`
  - **`smpCcbByConnId`** is `0x5375FC..0x537742` (326 B). The CCB array is at `0x20070AEC` with **76-B stride**. The ID is truncated to a byte with no upper bound. A zero ID triggers a 5-stage product logging cascade. `pre-consolidation:g2/analysis/smp-ccb-candidate-20261010/REPORT.md`
  - **`SmpDbService`** is `0x542960..0x5429F2` (146 B). It uses a 10-record table at `0x200708EC` and config pointer cell `0x200004B8`. Helpers: in-use `0x541E50`, timer test `0x541E34`, timer start `0x52A4C4`. It divides with `sdiv`, so divisor 0 yields 0. `pre-consolidation:g2/analysis/smp-db-candidate-20261010/REPORT.md`
  - **`smpSmExecute`** is `0x56EE62..0x56F144` (738 B).
    - It checks global +248, CCB pointer +72 and its first byte.
    - Name helpers are `0x56D454` and `0x56D31E`.
    - The tail (`0x56F0EC`) reads CCB +61/+62. Role == 1 selects the table group at base +228/+232. It walks the state table, then a 4-triple fallback, writes the next state and dispatches an indirect action. The base is `0x20070AEC` (literal `0x56F154`).
    - The log formats are `"SMP Exe: evt=%s st=%s"` `0x77BF14` and `"smpSmExecute event=%d state=%d"` `0x765710`.

    `pre-consolidation:g2/analysis/smp-sm-dispatch-tail-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-smp-format-20261010/REPORT.md`
  - **Logging helpers.** Gate `0x4C9C50` reads byte `0x2007502F`. The flags getter `0x43D0CE` reads byte `0x20004543` (bit 1 used). Comparator `0x44B610..0x44B63A` (42 B) is a memcmp-like routine. `pre-consolidation:g2/analysis/diagnostic-flags-candidate-20261010/REPORT.md`, `pre-consolidation:g2/analysis/smp-provider-candidate-20261010/REPORT.md`
- **HCI reset path.**
  - `HciCoreHandler` `0x530CB2..0x530D30` calls the event processor `0x56B390..0x56B7BC`. If the reset-active byte (ctx+21) is set, it then runs `hciCoreResetSequence` `0x569B56..0x569D26` regardless of the processor's result.
  - The command-complete processor is `0x56B182`, and flow control is `0x52AEF8`.
  - `HciLeReadSupStatesCmd` `0x52B37C` builds 0x201C via `0x52AE38` and sends it with `0x52AE5E`.
  - **The 0x201C reply is copied without checking the status byte (offset 5):** 8 bytes are copied from offset 6 to `0x200714D8` inside the HCI CB `0x20071478`. No stock reader of that bitmap was found.

  `pre-consolidation:g2/analysis/emulator-upstream-fresh-2026-10-09-1810-source-track/HCI-201C-STOCK-BINDING.md`, `pre-consolidation:g2/analysis/emulator-upstream-fresh-2026-10-09-1810-source-track/HCI-201C-DATAFLOW-RESULT.md`

---

## 6. Radio (EM9305) host-side board and transport

- **IRQ setup.**
  - `HciDrvRadioBoot` `0x4B48A6` registers ch0 pin 117 with handler `0x4B4A98` and argument NULL. This is bank 3 bit 21, using slots `0x200683FC`/`0x20068AFC`.
  - It enables GPIO117 through `0x52DD58`.
  - It sets IRQ59 priority 4 (IPR byte `0x40`) and NVIC ISER1 bit 27.

  `pre-consolidation:g2/analysis/radio-gpio-consumer-2026-10-05/REPORT.md`
- **ISR callback `0x4B4A98`.** It increments the counter at `0x20074640`, reads the handler-ID byte at `0x20074FCB` (= 7), and calls `WsfSetEvent(7, 1)`. It does **not** do an HCI transfer in the ISR. `pre-consolidation:g2/analysis/radio-gpio-consumer-2026-10-05/REPORT.md`
- **Pin 117 wrappers.** Enable `0x52DD58` and disable `0x52DD6A` return the literal 117, not a status. Disabling does not clear STAT, unregister the callback, touch the NVIC or drain WSF. `pre-consolidation:g2/analysis/radio-gpio-control-2026-10-05/REPORT.md`
- **Shutdown slice.** In `HciDrvRadioShutdown` the slice `0x4B49D0..0x4B49E6` runs, in order:
  1. `WsfTimerStop(0x20073E64)`
  2. disable pin 117 IRQ
  3. clear pin 136 (helper: low byte 0 → WTC4 `0x40010468`, otherwise WTS4 `0x4001044C`, bit 8)
  4. the idle-pins helper `0x52DD7C` (24 B, void): clears pin 93 (WTC2 `0x40010460`, mask `0x20000000`), then sets pin 138 config to raw 3 (word `0x78EE48`); statuses ignored, not atomic
  5. after the slice: caller-global clear, then transport release `0x52DF12`

  `pre-consolidation:g2/analysis/radio-timer-stop-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/ambiq-gpio-board-2026-10-05/REPORT.md`
- **Transport release `0x52DF12`.**
  - The wrapper is `{instance u32 @0, HAL handle @4, init byte @8, power byte @9}`. Instance ≥ 9 returns 1.
  - Steps:
    1. pads `0x4C2E30(inst,0)`
    2. disable-like `0x55C430`
    3. if byte 9 is set, power-like `0x55C7E8(h,2,1)`; clear byte 9
    4. uninit-like `0x55C286`; clear byte 8
    5. return 0
  - All statuses are ignored and the handle is not cleared.

  `pre-consolidation:g2/analysis/radio-transport-pads-2026-10-05/pseudocode.md`
- **Pad dispatcher `0x4C2E30` (570 B).** It accepts instance < 8 and builds key = `(u8)cmd | inst<<2`. Key 4k drives four pads; key 4k+1 drives the first and third. Every pad config reloads word `0x78EE48` (= 3) and ignores the status. `pre-consolidation:g2/analysis/radio-transport-pads-2026-10-05/pseudocode.md`

| Instance | Command 0 pads | Command 1 pads |
|---|---|---|
| 0 | 5, 7, 6, 50 | 5, 6 |
| 1 | 8, 10, 9, 51 | 8, 9 |
| 2 | 25, 27, 26, 11 | 25, 26 |
| 3 | 31, 33, 32, 13 | 31, 32 |
| 4 | 34, 36, 35, 16 | 34, 35 |
| 5 | 47, 49, 48, 17 | 47, 48 |
| 6 | 61, 63, 62, 117 | 61, 62 |
| 7 | 22, 24, 23, 19 | 22, 23 |

  Source: `pre-consolidation:g2/analysis/radio-transport-pads-2026-10-05/pseudocode.md`.
- **IOM-like helpers (names inferred).**
  - Local CQ term `0x55C11A` (32 B): clears slot +0x828 even if CQ validation fails, and returns 0.
  - Disable `0x55C430` (104 B): pending word +0x24 ≠ 0 returns 3. Otherwise it clears reg `0x11C` bit 0, then bit 4 (separately), runs forced CQ term, and clears enable.
  - Uninitialize `0x55C286` (54 B): clears init even if disable reported busy, so enable can stay set.

  `pre-consolidation:g2/analysis/radio-iom-release-2026-10-05/pseudocode.md`
- **Power control `0x55C7E8` (op 2, retain 1).**
  - It requires `(reg 0x248 & 6) == 4` and pending == 0.
  - It snapshots registers into the handle: `0x104→+0x86C`, `0x210→+0x870`, `0x118→+0x874`, `0x11C→+0x878`, `0x228→+0x87C`, `0x22C→+0x880`, `0x234→+0x884`, `0x23C→+0x888`, `0x240→+0x88C`, `0x244→+0x890`, `0x280→+0x894`, `0x2C0→+0x898`, `0x200→+0x89C`.
  - If reg `0x228` (= CQCFG; aliases the register that CMDQ-disable writes) bit 0 is set, it pauses CQ via `0x55C168`.
  - It sets flag +0x868 = 1, then clears `0x11C` bits 0 and 4.
  - It then calls `0x47F7AE((u8)(module+3))` and discards the result, then `0x4C4530(4, …)` and returns that.
  - Stock CQ descriptor rows are at `0x6C0F40`.

  `pre-consolidation:g2/analysis/radio-iom-power-prepare-2026-10-05/pseudocode.md`, `pre-consolidation:g2/analysis/radio-iom-power-prepare-2026-10-05/REPORT.md`

---

## 7. Logging stack

### 7.1 EasyLogger `elog_output` at `0x43D574..0x43D976` (1,026 B)

The analysis directories called this body the "extended logger". Its ABI and state agree with EasyLogger 2.2.99, whose configuration is in [libraries.md](libraries.md): five 33-byte tag-level slots, per-level format masks and a 1,024-byte buffer. The memory map also labels `0x20070BE8` as the elog object and `0x2007456C` as the assert hook.

- **ABI.** r0 level, r1 tag/module, r2 file, r3 function; on the stack: line, format, then varargs. After the prologue the live va pointer is at SP+80. `pre-consolidation:g2/analysis/extended-log-whole-smp-20261010/REPORT.md`
- **Interrupt and fatal paths.**
  - IPSR ≠ 0 returns immediately, so nothing is logged from an ISR.
  - Level ≥ 6 checks cell `0x2007456C`. If it is nonzero, it calls `cb(0x76B634, 0x78A988, 572)`. If it is zero, it logs recursively and then enters the non-returning loop `0x44B0AE`.
  - A NULL module in policy `0x43D4B0` takes the same route with line 481.
  - The installed callback target is unknown.

  `pre-consolidation:g2/analysis/extended-log-float-runtime-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-policy-20261010/REPORT.md`
- **State at `0x20070BE8`** (literal `0x43DA70`).

| Offset | Meaning |
|---|---|
| +1 | module filter |
| +32 | output-token filter string |
| +216 + 4·level | per-level prefix mask (date/time/tick/file/line/function) |
| +240 | module-policy enable |
| +245 | colour/suffix enable |

  Level and colour string tables are at `0x20000974`/`0x2000098C`. Module policy has 5 rows of stride 33: level +49, name (30 B) +50, active +81. The default level is 5. `pre-consolidation:g2/analysis/extended-log-whole-smp-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-module-policy-20261010/REPORT.md`
- **Helpers.**

| Helper | Stock | Notes |
|---|---|---|
| guard enter / exit | `0x43D416` / `0x43D438` | Call lock `0x44AA98` / unlock `0x44AAA0` |
| policy helpers | `0x43D97C`, `0x43D9F0`, `0x43DA0A` | |
| post-format suffix | `0x43D8DC..0x43D970` | |
| shared buffer | `0x2006BD30` | |
| append | `0x44B668..0x44B70A` | Copies while offset < 1024. Writes **no** terminator. NULL asserts. |
| output | `0x44AA80..0x44AA98` | `submit(buf,len,0,(u8)level)`, then `signal(*0x20074570, 1)` |
| token search (strstr) | `0x44B63A..0x44B666` | Uses strchr `0x481818` |
| strlen | `0x44A43C` | |
| memset-like | `0x43C0E4..0x43C14A` | |
| timestamp | `0x44B728` | `snprintf(buf,5,"%ld" @0x43DA6C, tick)` |
| time providers | `0x44AAA8`, `0x44AB14`, `0x44AB1C` | |

  Sources: `pre-consolidation:g2/analysis/extended-log-frontier-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-append-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-output-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-token-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-memory-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-time-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-postformat-20261010/REPORT.md`.
- **Formatter `0x44B76C`** (vsnprintf-like, over DLIB `printf_core` `0x481836`).
  - `%p` is lowercase hex with **no** `0x` prefix.
  - It handles flags `0`/`-`/`#`, widths, `%.*s`, `l`/`z`, `%c`, and `%llu`/`%lld` as two words.
  - `%f` uses `vmul.f64` at `0x4D435C`. Float arguments are promoted to doubles at stack +8/+16/+24 (caller `0x49D580`).

  `pre-consolidation:g2/analysis/extended-log-common-format-20261010/REPORT.md`
- **Caller census.** There are 6,239 direct BLs to `0x43D574`. Of these, 6,227 resolve to flash format literals (5,032 distinct formats). The 12 runtime-format sites are inside wrapper `0x56D478`: four use r8 (its r0 format parameter, 30 callers) and eight use a stack hex-dump buffer at sp+8. Eighteen sites use `%f`. `pre-consolidation:g2/analysis/extended-log-caller-inventory-20261010/REPORT.md`, `pre-consolidation:g2/analysis/extended-log-float-runtime-20261010/REPORT.md`

### 7.2 Other loggers and printers

- **Short event logger `0x43CE9E..0x43CF02` (100 B).** It is also `audio_log_simple`; older notes mislabel it "compress".
  - It reads a policy byte via `0x44A9AE` and rejects IPSR ≠ 0.
  - It checks the lock word `0x20074388`.
  - The token is the high 10 bits of r0 OR the low 22 bits of r1.
  - It takes the lock with timeout 500, calls short formatter `0x43CB84(r2 fmt, &varargs)`, and unlocks.
  - It always returns 0.

  `pre-consolidation:g2/analysis/main-flashdb-short-log-20261010/REPORT.md`
- **Diagnostic print `0x4733EE..0x47341A`** (FlashDB `FDB_PRINT` and WsfTrace).
  - It returns 0 if the sink pointer cell `0x200742F0` is NULL.
  - Otherwise it calls `0x473036(buffer 0x2006B930, fmt, va)`, reloads the sink, and calls `sink(buffer)`.
  - `0x473036` is an AmbiqSuite R3.2.0-adapted `am_util_stdio` vsprintf. It takes **no capacity** argument. Its newline-translation cell is `0x20074F7F`.

  `pre-consolidation:g2/analysis/main-flashdb-short-log-20261010/REPORT.md`, `pre-consolidation:g2/analysis/main-print-lower-frontier-20261010/REPORT.md`

---

## 8. FlashDB 2.1.1 and FAL in main

- **Configuration proofs.** These come from original bytes plus pinned headers:
  - **Short enums.** The KVDB object is 2,220 B (`0x8AC`) with 64/64 caches; default enums would make it 2,744. The KV object is 88 B (value_len +12, addr.value +84); default enums would give 92/+16/+88.
  - **`FDB_WRITE_GRAN = 1`.** The KV header magic is at +4; granularity 8/32/64/128 would put it at 8/20/40/80.
  - **`FDB_KV_NAME_MAX = 64`.** `create_kv_blob` `0x544D60` rejects `strlen ≥ 65`; values 61–65 were tested.

  `pre-consolidation:g2/analysis/flashdb-blob-build-interface-20261010-implementation/REPORT.md`, `pre-consolidation:g2/analysis/flashdb-provider-config-20261010-implementation/REPORT.md`, `pre-consolidation:g2/analysis/flashdb-provider-execution-20261010-implementation/REPORT.md`
- **DB object fields.**

| Offset | Field |
|---|---|
| +8 | name/path pointer |
| +12 | sector size |
| +16 | max size |
| +24 | `init_ok` |
| +25 | file-mode flag |
| +28 / +32 | lock / unlock |
| +168 | KV cache, 64 × 8 B |
| +680 | sector cache, 64 × 24 B (address at +4) |

  `pre-consolidation:g2/analysis/main-flashdb-short-log-20261010/REPORT.md`
- **App wrapper `SVC_FlashDBBlobRead` `[0x54116E,0x5411F2)` (132 B).**
  - It selects db = `0x2005DFFC + (idx&0xFF)·0x8AC`, narrows len to u16, builds a 20-B `fdb_blob` (buf +0, size +4, saved.len +16), and calls `fdb_kv_get_blob` `0x54454A`.
  - It calls `osKernelGetTickCount` twice and ignores the result.
  - If `saved.len == 0`: flag bit 1 logs through `elog_output` (level 1, line 241, `"get the %s value fail, len = %d\n"`). Flag bit 0 or 2 logs through the short logger with token `0x04800000`.
  - It has 9 callers: `0x4D9578`, `0x4D965E`, `0x4D981C`, `0x4D9956`, `0x4D99E8`, `0x5105FC`, `0x5106AE`, `0x510852`, `0x510948`.
  - Literal pool:

| Literal | Value | Meaning |
|---|---|---|
| `0x5412C8` | `0x2005DFFC` | DB array |
| `0x541268` | `0x78E54C` | `db.api` |
| `0x541264` | `0x6E4CC8` | build path |
| `0x5412D0` | `0x783190` | function name |
| `0x5412CC` | `0x75996C` | format |
| `0x5412D4` | `0x743150` | prefixed format variant |

  `pre-consolidation:g2/analysis/main-flashdb-import-frontier-20261010/REPORT.md`, `pre-consolidation:g2/analysis/rea-wide-mapping-exhaustion-20261010-daybreak-low/REPORT.md`
- **Function map** (all pinned 2.1.1 bodies):

| Function | Stock | Function | Stock |
|---|---|---|---|
| `update_sector_cache` (picks the **last** empty slot) | `0x543C48..0x543CC0` | `get_sector_from_cache` | `0x543CC0..0x543CEC` |
| `update_kv_cache` | `0x543D1C..0x543E28` | `get_kv_from_cache` | `0x543E28..0x543EE8` |
| `find_next_kv_addr` | `0x543EE8..0x543F8C` | `get_next_kv_addr` | `0x543F8C..0x544000` |
| `read_kv` | `0x544000..0x54418E` | `read_sector_info` | `0x54418E..0x544374` |
| `get_next_sector_addr` | `0x544374..0x5443B0` | `kv_iterator` | `0x5443B0..0x54443A` |
| `find_kv_cb` / `find_kv_no_cache` | `0x54443A` / `0x54447A` | `find_kv` | `0x54449A..0x5444F4` |
| `get_kv` (ignores the read result) | `0x5444F4..0x54454A` | `fdb_kv_get_blob` | `0x54454A..0x5445B2` |
| `write_kv_hdr` | `0x5445B2` | `create_kv_blob` | `0x544D60` |
| `fdb_calc_crc32` (0xEDB88320, table) | `0x585840..0x585870` | `_fdb_set_status` / `_fdb_get_status` / `_fdb_write_status` | `0x585870` / `0x5858A8` / `0x5858D8` |
| `_fdb_continue_ff_addr` (ignores read errors) | `0x5859A0..0x585A12` | `_fdb_flash_read` / `_fdb_flash_write` (FAL ignores sync) | `0x585A12` / `0x585A52` |
| `_fdb_db_path` (flag db+25, ptr db+8) | `0x585C94..0x585CA4` | | |

  `pre-consolidation:g2/analysis/main-flashdb-short-log-20261010/REPORT.md`
- **`write_kv_hdr`.**
  - It calls status `0x5858D8(…,6,1,false)`.
  - **Only if the low byte of the result is 0** (UXTB at `0x5445D2`) does it call flash-write `0x585A52(addr+4, hdr+4, 20, false)`.
  - Its results are narrowed to u8.

  `pre-consolidation:g2/analysis/flashdb-provider-execution-20261010-implementation/CORRECTION.md`
- **FAL.** Shapes match RT-Thread FAL `aa0211218634a613d3638425a830854bd07a0b76`, but that pin is not verified as the stock source.
  - Cache fill is `0x597C6C`. `fal_partition_init`'s static branch is `0x597CAE`: table base `0x6D5358`, count 2 at `0x200745E0`, table pointer at `0x200745DC`.
  - `flash_device_find_by_part` `0x597D10` computes `(part−base)>>6`, so rows are 64 B. The device cache is at `0x20074140`.
  - `fal_partition_read` `0x597D34` and `_write` `0x597D72` use partition offset +0x34 and length +0x38, and device ops +0x28/+0x2C. The uint32 bounds check can wrap.
  - `fal_flash_device_find` `0x597E54` uses strncmp(…, 24). The table at `0x78F0A4` holds 1 device, `0x722B30` (count at `0x78F0A8`).

  `pre-consolidation:g2/analysis/main-flashdb-short-log-20261010/REPORT.md`

---

## 9. Other libraries in main

- **TLSF v3.1 (`deff9ab5`).**
  - Entry points:

| Function | Stock |
|---|---|
| `tlsf_create` | `0x4D06EC` (42 B) |
| `tlsf_malloc` | `0x4D0722` (34 B) |
| `tlsf_free` | `0x4D0808` (74 B) |
| `tlsf_realloc` | `0x4D0868` (226 B) |
| assert | `0x4D09B4` |
| internal | `0x4CFF6C`, `0x4CFF9A`, `0x4CFFC2`, `0x4D0524` (init, takes r0 only) |

  - The control block is `0xC74` B: 24 FL × 32 SL, SL bitmaps at +0x14, free lists at +0x74, row stride `0x80`.
  - **The stock uses the portable generic bit-scan fallback** (public TLSF has no IAR branch): generic fls `[0x4CFD18,0x4CFD56)`; ffs `[0x4CFD56,0x4CFD66)`, which computes `x&-x` then subtracts 1; fls wrapper `[0x4CFD66,0x4CFD70)`.
  - Behaviour equals pinned v3.1 over a 64 KiB arena, but the public compiled bodies differ in bytes.

  `pre-consolidation:g2/analysis/tlsf-main-source-comparison-20261010-implementation/REPORT.md`, `pre-consolidation:g2/analysis/tlsf-main-runtime-boundary-20261010-implementation/REPORT.md`, `pre-consolidation:g2/analysis/rea-wide-mapping-exhaustion-20261010-daybreak-low/REPORT.md`
- **LZ4.**
  - Entry points: `read_variable_length` `0x54EE90..0x54EF06`, `LZ4_decompress_generic` `0x54EF08..0x54F338`, `LZ4_decompress_safe` `0x54F338..0x54F356`, local helpers `0x54EE18..0x54EE8C`.
  - Behaviour is identical to both v1.9.4 and v1.10.0 on the discriminator set, so no version is selected.
  - Offset 0 is accepted, as in upstream; the spec calls such a block corrupt.
  - A zero compressed size returns −1. Token `00` returns 0.
  - **Outer caller `0x4E0C0C..0x4E0C34`** returns 0 for any NULL or zero argument and returns 0 for any result < 1, so it hides decoder errors. The emulator's `0x56192E` call site belongs to a different firmware version.

  `pre-consolidation:g2/analysis/apollo-lz4-source-discriminator-20261009T211300Z/pseudocode.md`
- **TinyFrame CRC.** The update at `[0x491730,0x49174E)` (30 B) computes `crc = T[(crc^b)&0xFF] ^ (crc>>8)`. The table literal at `0x491EF0` points to a 512-B table, which is reflected polynomial `0xA001` (CRC-16/ARC). The window `[0x4916C8,0x491752)` also holds lock, unlock, init and final helpers. `pre-consolidation:g2/analysis/tinyframe-checksum-build-gap-20261010-implementation/REPORT.md`
- **NemaGFX.**
  - Stock `nema_cl_bind_sectored_circular` `0x5143D4..0x5144BA` is 230 B (SHA `1b72806a…`).
  - The SDK 5.2 IAR 9.70.1.475 `nema_cmdlist.o` symbol is 222 B. Stock has an extra `ldr r2,[r0,#24]; bic r2,#0x20; str` at `0x514476`, which clears cmdlist flag bit 5. That object is therefore not the stock producer.
  - Lineage is unresolved. A NEMAP 1.4.15 note moved the circular-flag set from unbind to bind, but that does not prove this is the same change.
  - Related: `nema_set_error` `0x4B127C`; `nema_context` cell `0x20074EFC` (literal `0x514B78`).
  - The SDK header says 1.4.12 while its changelog reaches 1.4.17.

  `pre-consolidation:g2/analysis/ambiq-520-iar-nema-acquisition-2026-10-09-source-track/FINAL-STATIC-RESULT.md`, `pre-consolidation:g2/analysis/ambiq-520-iar-nema-acquisition-2026-10-09-source-track/LINEAGE-RESULT.md`
- **CMSIS-DSP is probably not linked.** Twenty functions from the SDK 5.2 IAR M55 DSP archive (`iar_cortexM55f_math.a`, IAR 9.60.4.438) were searched for, plus four large tables (`armBitRevTable`, `sinTable_f32`, `twiddleCoef_4096`, `twiddleCoef_rfft_4096`). There were zero exact hits in main. `pre-consolidation:g2/analysis/cmsis-m55-iar-inclusion-2026-10-09-source-track/REPORT.md`

---

## 10. Peripheral drivers in main

- **TDK ICM-45608 host driver.**
  - `semantic_set_orientation_matrix` `0x4A460C..0x4A46B0` turns 9 floats into a Q14 cache at `0x20000E00`, raw floats at `0x20000E38`, and Q30 values at `0x20000E14` (columns 0/1 negated). Its caller is `HUB_IMUCalibParaInit` `0x4A6BCE`, via `0x4A6C02`.
  - Mounting writer `0x507710..0x507726` writes SRAM `0x1AC`, 18 B, directly from the Q14 buffer. The public driver uses an int8 conversion here; stock does not.
  - SRAM write `0x508E92` → `0x508FA6`: validates with `0x508ED2`, sends 3 B (address hi/lo plus the first byte) to reg `0x7C`, then the remaining bytes one at a time to `0x7E`. Delay callback is device+12 with argument 4. Direct reg write is `0x508EB6`.
  - Device context is `0x20073020`: read `0x4A35B0`, write `0x4A35EA`, delay `0x491102`. Bus 4, I2C address `0x69`. Bus functions are `0x50436E`/`0x5044B4`.
  - GAF entry `0x506ECA` (caller `0x4A4054`) reads ODR registers `0x1B`/`0x1C`. It writes a 125-B patch (`0x6D53D8`, SHA `80eb396b…`) to SRAM `0xC80`, then a 4-B key (`f1 70 0c c0`) to SRAM `0xB4`.
  - **There is no conditional unequal-ODR write to SRAM `0x50`.** That rules out TDK 1.1.8 as-is. The exact older revision has not been chosen.

  `pre-consolidation:g2/analysis/tdk-transport-independent-review-2026-10-09/REPORT.md`, `pre-consolidation:g2/analysis/tdk-stock-binding-search-2026-10-09/REPORT.md`
- **BQ27427 fuel gauge.**
  - The descriptor table is in decoded SRAM `0x200006EC..0x20000724`: seven 8-B entries `{subclass, block, offset, type, …, value}`. Subclasses: 82/82/82/64/82/81/105.
  - Configure `0x53BB8C..0x53BCDA` (root literal `0x53C1CC`) writes **0x28 over the whole byte** at subclass 105, block 0, offset 5. Zephyr's CC Gain workaround only clears bit 7.
  - Generic update is `0x53B6F0` (valid flag at buffer+34, dirty at +35).
  - Commit `0x53BA32` writes class, block and 32 B, then the checksum (`0x53B522`) to reg 60.

  `pre-consolidation:g2/analysis/bq27427-descriptor-binding-2026-10-09/REPORT.md`
- **MX25U25643G NOR.**
  - The JEDEC ID is `C2 25 39`; stock packs it as `0x002539C2` (little-endian).
  - Commands used: 9F, 03, 02, 20, B7 (EN4B) and 6C (QREAD4B: 1-1-4, 8 dummy cycles, requires QE, not in QPI).
  - The vendor LLD 1.1b is **Macronix-proprietary, internal use only**.

  `pre-consolidation:g2/analysis/macronix-official-sample-discovery-2026-10-09/REPORT.md`
- **OPT3007.** `ti_opt3007_assignRegistermap` `0x5135E0..0x513734` holds 19 register triples. The Linux `opt3001.c` (`ffc25326`, GPL-2.0) matches the protocol: ID registers `0x7E`/`0x7F`, byte-swapped 16-bit reads, 4-bit exponent and 12-bit mantissa. `pre-consolidation:g2/analysis/internal-sdk-discovery-2026-10-09/REPORT.md`
- **Display L8 assets.** All six are colour format 6, flags 0, stride = width.
  - Path: constructor `0x5BF332` → `0x5BF2F8` → image setter `0x498680`.
  - Decoder registration `0x4C794C`: header callback `0x4C79D1`, open callback `0x4C7B25`. The pixel pointer is at descriptor +0x10.
  - Draw-buffer init is `0x48B762` → `0x48AEF8`; it rejects buffers with too little storage.

| Descriptor | Size (px) |
|---|---|
| `0x768374` | 34×24 |
| `0x7682CC` | 68×28 |
| `0x7682E8` | 163×52 |
| `0x768320` | 44×32 |
| `0x768358` | 187×64 |
| `0x76833C` | 86×50 |

  `pre-consolidation:g2/analysis/firmware-byte-map-2026-10-05/README.md`

---

## 11. Even bootloader (BL, base `0x410000`)

**Startup.**
- `0x432910` writes `VTOR=0x410000`. The stack-limit literal is `0x2007D000`.
- `0x43299C` walks the scatter/init records at `0x4330D8..0x433120`. Each slot-relative callback returns the next record; this is **not** a constructor array.
- The OTA payload does not contain ROM MRAM-program `0x0200FF21`, the ROM entries `0x41`/`0x49`, or the SBL at `[0x400000,0x410000)`.
- A 22-byte compressed ITCM helper expands to 24 B. The bootloader may therefore populate its own ITCM `0x40` region, as main does; check that before treating `0x41` as ROM.

Sources: `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/RECOVERY-AND-CHECKLIST.md`, `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/integrated-status/remaining-providers-current.md`.

**Pointer inventory.** Five windows in the locked 2.2.6.10 bootloader
suggested Thumb references to `0x42F89C`. At `0x41E5D0`, `0x41E830`,
`0x41E936`, `0x41EF8C`, and `0x41F022`, the bytes `9D F8 42 00`
decode to `ldrb.w r0, [sp, #66]`. Both GNU objdump and Capstone agree
when decoding from the historical function entry at `0x41E47A`.
Reading those instruction bytes as a little-endian word produced
`0x0042F89D` and caused the five false positives. This resolves those
five source windows. The role of the bytes at `0x42F89C` still requires
its own evidence.

The same sweep identified eleven aligned literal words for three source
paths. Capstone decoded a PC-relative word load to each literal from the
historical function ranges. The targets are NUL-terminated ASCII paths
ending in `lfs.c` at `0x43168C` (seven literals), `tlsf.c` at
`0x431A04` (two), and `drv_mx25u25643g.c` at `0x431540` (two).
Those literal values reference data in the bootloader payload.
Extending that check to the other source paths, diagnostics, assertions,
and known module labels verified 86 aligned literal words referencing 75
strings. Capstone identified a PC-relative load for each word, and GNU
objdump reproduced one load per word. The strings occupy 4,017 distinct
payload bytes including their NUL terminators. Four candidate literal
words in this scan still lack an instruction reference.

**Startup transforms across stock releases.** The dispatcher reached by the
startup branch has the same instruction bytes in all ten archived releases
from 2.2.6.10 through 2.5.0.14. Its 72-byte table supplies one zero-fill row
and three decode rows. The decoder is at `0x415326` in each payload and
has the same instruction bytes. Unicorn replay consumed each full encoded
span and reproduced the same decoded bytes with zero-filled and
`0xA5`-filled destination memory.

| Stock release | Dispatcher | Decoded DTCM bytes at `0x20000000` | End of zero fill from `0x20081000` |
|---|---:|---:|---:|
| 2.2.6.10 / 2.2.7.14 | `0x43299C` | 1,371 | `0x200F5100` |
| 2.2.8.4 | `0x432968` | 1,371 | `0x200F5100` |
| 2.2.9.22 | `0x432D18` | 1,375 | `0x200F5100` |
| 2.2.10.10 | `0x432CE4` | 1,375 | `0x200F5100` |
| 2.3.0.24 | `0x432D20` | 1,375 | `0x200F5100` |
| 2.3.2.14 | `0x432D24` | 1,375 | `0x20140100` |
| 2.4.0.24 / 2.4.1.4 / 2.5.0.14 | `0x432D34` | 1,375 | `0x20140100` |

Every replay also wrote 24 bytes at `0x40` and 4,096 bytes at
`0x20080000`. The zero-fill ranges are derived from the descriptor words.
The replays executed the decoder rows only.

| Area | Stock BL address → role | Src |
|---|---|---|
| Kernel/CMSIS | Context guard `0x41602A` (IPSR ≠ 0 rejects; mode `0x418B56` == 1 allows; otherwise PRIMASK/BASEPRI ≠ 0 rejects). State `0x416088` (mode 0 → 3, mode 2 → 2, else word `0x200270D4` == 1). Init `0x416058` and start `0x4160B0` (state 0 → 1 → 2; calls no-op `0x416028`, then scheduler start `0x418148`). Tick `0x4160E8` reads `0x20027148`. Thread new `0x4160FE`. Terminate `0x416200`. Flags set/wait `0x41623A`/`0x4162C4`. Task delay `0x416378`. | `pre-consolidation:g2/analysis/bootloader-source-candidate-20261010/REPORT.md` |
| Queues | Submit `0x41649A`: guard → −6, NULL → −4, lower result 1 → 0, else → −3. Envelope `0x41937C..0x4193DE` is a 12-B `{class,payload,event}` record on queue `0x20027180`; class < 6 uses blocking put `0x419EC0`, ≥ 6 uses the ISR put. Create/put/get `0x416816`/`0x4168A2`/`0x416920`. Static ctor `0x419C9C`. Init `0x419D68`. Reset `0x419BE8`. Dynamic `0x419D08` (80 B from heap `0x419730`). Destroy `0x41A470` and free `0x419830`. Queue fields: count +0x38, max +0x3C, item +0x40, static flag +0x46, type +0x4C. Heap arena is 81,920 B. | same; `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/integrated-status/semaphore-REPORT.md` |
| Mutex/semaphore | Mutex create `0x416610` (record `0x433D28`; elog mutex static 80 B at `0x20026CB0`). Acquire/release `0x4166AA`/`0x416710`. Semaphore create `0x416762` (maximum 1 → type 3, > 1 → type 2; handle stored at `0x20027104`). | same |
| Scheduler/port | Suspend `0x4181D8` (depth `0x2002716C`). Reschedule `0x41B3D0` (PendSV). BASEPRI mask `0x41B2F8`; **clang -O2 output is byte-identical** to its 22 B. Critical save `0x41B8EC`. Task return `0x41B390`. Malloc-failed hook `0x41B5F6`. Stack-overflow hook `0x41B600` (name at TCB+0x34). Idle cleanup `0x418A98`. | `pre-consolidation:g2/analysis/bootloader-source-candidate-20261010/REPORT.md` |
| Core setup | CPACR `0x41AC44` (sets `0x00F00000`). FPCCR lazy mode `0x41AC5A`. I-cache enable `0x41E1E8` (guard `0xE001E300`, CCR bit 17, ICIALLU `0xE000EF50`). D-cache `0x41E266`. Cache maintain `0x41E348..0x41E442`. | same |
| Delay | `0x41D1C0` (80 B, float math, then the ROM cycle routine). Wrappers `0x41F9D8`/`0x41F9E6`. | same |
| Logging | EasyLogger output `0x4176CE` uses the canonical `(level,tag,file,func,line,fmt,…)` order. Setters `0x4173CA`/`0x417438`/`0x417510`/`0x4174A6`. Plain printf `0x415FAE..0x415FDA` (callback slot `0x200270CC`, buffer `0x20024CD0`; restores incoming R3 into R1). elog snprintf/vsnprintf `0x41B218`/`0x41B25C`. The littlefs callbacks use `0x415FAE`, but mount errors (`0x4210C8`/`0x4211B0`/`0x421210`) use `0x4176CE`; the two ABIs differ. | same |
| NOR/MSPI | Status PIO `0x4205F4..0x42069E` (instr, addr, flag, dst, len; the ready poll at `0x42074E` sends instr 5, len 1). Command transfer `0x42069E..0x42074E` (error format at `0x431468`). Erase `0x420A08`. Program `0x420B0C`. Mode-switch call sites `0x420C80`/`0x420D92`. littlefs read/prog/erase `0x4212D8`/`0x421310`/`0x421348`. Clock request `0x4222F0` (class 4). HAL power control `0x426808`. memset `0x426C10`. | same |
| NOR read quirks | One 24-B RX PIO command (`0x6C`, turnaround 1, timeout 1,000,000). It checks only the start address. Any nonzero status maps to `LFS_ERR_IO`. | `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/CONTINUING-SOURCE.md` |
| Platform/IOM | Configure `0x41F846` (four 28-B rows). Init table `0x41F9F8` (four records). Device-mode publish `0x41FADC`. Allocator init `0x41FD70` ("tlsf init.", line 19). Main init `0x41B862`. Context claim/enable/IRQ/transaction/configure `0x42C4C6`/`0x42C538`/`0x42C63A`/`0x42C988`/`0x42CC34`. NVIC enable `0x430470` (IRQ 10). Retry `0x43048E`. Descriptor publisher `0x42C45A` (32-B entries at ctx+0x854). Service `0x42C6F8`. Bring-up `0x430000..0x4301D6`. | same; `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/integrated-status/semaphore-REPORT.md` |
| DFU | Send `0x42DCA2` (10-word message). Terminal `0x42E1DA` (DFU flag bit 23). OTA-fail log `"Bootloader ota fail, system reset!!!"` at `0x42DE12`. Thread deinit `0x42DDDA`/`0x42E3CA`. Platform terminal `0x4329C4`. | `pre-consolidation:g2/analysis/bootloader-source-candidate-20261010/REPORT.md` |
| Power (PCM) | Startup power root `0x41C4B4` (unresolved). Dispatch `0x41CE52`. Power-state wrapper `0x41CD1A` (slot `0x20026E3C`). Boost service `0x41CDB8` (slot `0x20026E64`). Power-register read/update `0x41D90E`/`0x41D92C`. TON gate `0x41C838`. PCM2.2 spot timer `0x41CC48`/`0x41CCD6`. Event-A selectors 0 `0x427E84` and 2 `0x428240`. Timer service `0x42A04A` (state 2 → `0x428378`, 7 → `0x428A94`). Selector 8 `0x428BB0`. Transitions 14/15/16/17/18: `0x42944A`/`0x429524`/`0x42962C`/`0x429718`/`0x42984E`. Selector/walker `0x42A2B4`/`0x42A43A` (matrix `0x433498`). TON adjust `0x42A1BC`. Trims `0x42A4BC`. SPOT trims `0x42AE24`/`0x42AE6C` (these test the **low byte** of R0). PCM2.1 temperature `0x42BF54` is the same algorithm as PCM2.2 `0x42AC54` (S0 = −40.0f, MSPI selector 29, poll `(2500,0x400083E0,1,0)`). | same |
| BL009 callbacks | SRAM table: slot 8 at `0x20026E40` (`0x42D848` is `return 0`); slot 0x34 at `0x20026E6C` (ORs bits 0–1 of `0x400211A0`, sets ready byte `0x200271B8`); slot 0x38 at `0x20026E70` (reverses that). Timing callbacks gate on `0x200271A8` and write the low 10 bits of `0x40020080` (threshold 8/subtract 7, special 7/6). Config writes the low 6 bits of `0x40020088` and bits 15–16 of `0x400201B0`. The SPOT installer stores 29 callback addresses. | same |
| UART | Ctor `0x422AD4`. Power `0x422BA8`. Activate `0x422DC6`. Baud `0x422E28`. Config `0x42308E`. Status/mask `0x4236CE`/`0x423700`. Ring `0x4275EA`. Static pool of four contexts at `0x20024400..0x20024870`; rows published at `0x2002451C`/`0x20024638`/`0x20024754`. Row 3 borrows TX buffer `0x20080800` (1 KiB). | `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/integrated-status/REPORT.md` |
| ADC | Profile `0x42F020`, apply `0x42EA68`. Region `0x42E8D0..0x42F14E` (14 functions). Timer enable `0x40038040`. TEMP channel 8 skips correction. Correction keeps 12 bits. Power enter/leave errors are ignored. | same |
| Misc | ITM/debug release `0x423D20`/`0x423DD0`. Config/temp/logger sink `0x41C86C`/`0x41CA2C`/`0x41583C`. The clock mux `0x41AF84..0x41AFBC` restores pin register 15 when EXTREF is enabled without PLL. | same |

- **Device info.**
  - Mode-1 helper `0x41D294` (→ `0x41D792`) returns a 64-B `am_hal_mcuctrl_device_t`. Words 0–5 are part, ID0/ID1, revision, vendor, SKU. Word 6 = 1. **Word 7 (NVM size) is left untouched.** Words 8–11 are ITCM/DTCM/SSRAM/MRAM sizes in bytes. Words 12–15 are the JEDEC fields.
  - SKU low-bit memory tuples (KiB): (128,256,1024), (128,256,2048), (256,512,2048), (256,512,3072). SKU bits [3:2] select MRAM 1024/2048/3072/4096 KiB.
  - The symbol `opencfw_boot_device_clock_factors` is misnamed; its table holds memory sizes.
  - Range validation caches word 11 at `0x200270C8` and rejects addresses below 4000. It checks only `size < MRAM`, **not** address+size.
  - The INFO/OTP read service is `0x4213E6`.
  - Selector 0 returns a 16-B feature record of byte fields (proves byte-sized enums). Its trim word is read from INFO1 +0x244.

  `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/integrated-status/DEVICE-INFO-LAYOUT.md`
- **Library lineage.**
  - littlefs 2.10.1: `lfs_config` `0x431070`, public API `0x415128..0x41531C`.
  - TLSF v3.1: control `0xC74`, 24×32, arena `0x70800`.
  - EasyLogger 2.2.99 (`elog.c`/`elog_utils.c`) with a synchronous channel-1 sink.
  - MSPI HAL 5.1.0.
  - The FreeRTOS revision is **not** inherited from main.

  `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/upstream-worker/REPORT.md`

---

## 12. Other payload notes from these experiments

- **EM9305 v4.2 vs v4.6.** The public mirror `C0R3YY2/em9305_original` @ `e4412bc98d4e76d441d1226ca3696e53cfae5f54` contains the `emcore/bin/v4.2/standard` ihex and sym files. Forty named v4.2 bodies match stock exactly. Eighteen of them distinguish v4.2 from v4.6:

`IRQ_Cleaning`, `NVMEntry_CopyJLITable`, `NVM_AfterOperation`, `NVM_BeforeOperation`, `PML_Dbm2PmlRfPower`, `ProtTimer_StoreConfig`, `RF_BleChannel2RfChannel`, `RF_GetOutputPower`, `RF_Ln`, `RF_RfChannel2BleChannel`, `RF_SetMacTiming`, `RF_TestModeStart`, `SleepTimer_SetWakeupTime`, `VoltMon_UpdateFlags`, `gIRQ_PRIORITY`, `llPrbs9Payload`, `receiverTestCheckParameters`, `scan15_4CheckParameters` (whose size differs in v4.6).

  The files are kept under ignored `third-party/local-vendor/sources/em9305-v4.2-public-mirror/`. `pre-consolidation:g2/analysis/daybreak-source-frontier-20261010/REPORT.md`
- **GX8002 codec toolchain.** NationalChip's documentation names C-SKY Tools V3.10.15 Minilibc abiv2 B20190929 (GCC 6.3.0). The archive is `csky-elfabiv2-tools-x86_64-minilibc-20190929.tar.gz` (105,910,950 B, SHA `df33d1e1…`). The official share link has expired, and the tarball contains no LICENSE file. `lvp_aiot d4aa0094` requires CK804ef hard-float. `pre-consolidation:g2/analysis/emulator-upstream-dsp-provenance-2026-10-09-source-track/REPORT.md`
- **GX8002 callback root.**
  - Stored slot `0x10026D38` points to `0x20026D3C`, a 32-B sample-app descriptor: init `0x10208E4C`, event `0x10208F04`, loop `0x102091BC`, suspend `0x10208DEC`, resume `0x10208DCC`.
  - The loader copies 14,716 B to IRAM `0x10023400–0x10026D7C`, and BSS clearing starts at `0x20026D80`.
  - Whether IRAM is aliased into DRAM is unproven.

  `pre-consolidation:g2/analysis/callback-root-boundary-integration-2026-10-09/REPORT.md`

---

## 13. SDK 5.2 inventory, licensing and SDK bugs

- **Archive compilers.** The SDK has 55 archives:

| Archive | Compiler |
|---|---|
| Apollo510/510L/330P HAL+BSP | IAR 9.70.2.500 |
| CMSIS M55 DSP | IAR 9.60.4.438 |
| Nema IAR extension | IAR 9.40.2.374 |
| `lib_nema_apollo510_nemagfx.a` (SHA `8c620449…`) | IAR 9.70.1.475 |
| CryptoCell / mbedTLS 2.16.2 | GCC/Keil |

  No IAR DLIB/runtime archive is included. `pre-consolidation:g2/analysis/sdk-520-public-source-map-2026-10-09-source-track/REPORT.md`
- **Licensing.**
  - The AM-BSD-EULA is BSD-3-style but defers to third-party terms.
  - The ThinkSi grant covers headers and documentation only.
  - The Ambiq PDF terms restrict reverse engineering and unbundled redistribution.
  - **Nema binaries are therefore not redistributable** and cannot be public submodules.

  `pre-consolidation:g2/analysis/ambiq-520-iar-nema-acquisition-2026-10-09-source-track/LICENSE-AND-COMPARATOR-RESULT.md`
- **Access.** The SDK portal (`contentportal.ambiq.com`) requires login. `pre-consolidation:g2/analysis/middleware-iar-nema-gap-2026-10-09-source-track/OFFICIAL-ACCESS-FOLLOWUP.md`
- **`am_util_stdio_snprintf`/`vsnprintf` (SDK 5.2) is non-standard and unsafe.**
  - It copies accepted bytes **without a NUL**.
  - If capacity is too small it returns 0 and leaves the destination untouched.
  - It formats into the global `g_prfbuf` (1024 B, or 2048 B with 4096 alignment under `AM_PART_APOLLO5_API`) **before** checking n. Oversized input therefore overflows the internal buffer even when n = 0 or 1.

  `pre-consolidation:g2/analysis/sdk-formatter-buffer-20261010-implementation/REPORT.md`

---

## 14. Emulation and tool lessons

- **Unicorn 2.1.4 skips an instruction under memory hooks.** With a valid memory-access hook installed over accessed RAM, Unicorn can skip the first instruction after a false `ITcc`. This was reproduced in FreeRTOS O2 list insertion and FlashDB O1 `get_kv`. O0 builds and runs without hooks behave correctly. It is an engine bug; do not patch firmware or source around it. `pre-consolidation:g2/analysis/unicorn-it-divergence-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/flashdb-o1-read-diagnosis-20261010-implementation/REPORT.md`
- **Unicorn instruction gaps.**
  - The Unicorn M4 model rejects M55 `CSEL`/`CSET` and `MRS IPSR`.
  - M4, M7 and M33 cannot run `vmul.f64`. Use an M33-with-VFP model for FP64 bodies.
  - QEMU 11.1.2 MPS3-AN547 runs M55 FP64 but cannot map `0x438000`.
  - Unicorn on macOS crashes when creating an ARM engine; the Linux container works.
  - LZ4 `memmove` fails in continuous mode and works when single-stepped.

  `pre-consolidation:g2/analysis/extended-log-float-runtime-20261010/REPORT.md`, `pre-consolidation:g2/analysis/apollo-lz4-source-discriminator-20261009T211300Z/REPORT.md`, `pre-consolidation:g2/analysis/bootloader-source-candidate-20261010/REPORT.md`
- **Ablation (`97e051b4`).** It needs reviewed function starts and the Thumb state. Its direct-call inventory is complete only for functions ≤ 4,096 B, because of a hard per-function scan cap. Its whole-image graph assigns gap or data calls to the preceding function and drops call sites. `pre-consolidation:g2/analysis/ablation-whole-main-frontier-20261010-daybreak-low/REPORT.md`
- **Ghidra-MCP 7.0.0 (`9cc29c0f`).** On a single-body ELF the stored function body is degenerate, so CFG, xref and call-graph queries return empty. `get_function_pcode(granularity=high)` still recovers the full high P-code. `pre-consolidation:g2/analysis/ghidra-mcp-depth-20261010-daybreak/REPORT.md`
- **REA (Ghidra 12.1.4, ephemeral).** Use the whole-payload analysis ELF; it yields 7,341 procedures and 17,010 strings. Its types are low-confidence; for example it shows `undefined8` for `0x54454A`, which really returns in r0. `pre-consolidation:g2/analysis/rea-wide-mapping-exhaustion-20261010-daybreak-low/REPORT.md`

---

## 15. Stock quirks worth preserving (summary)

1. GPIO state-write has no pin bound and aliases bank 7 and pin 256. Interrupt-control does not validate the channel. `pre-consolidation:g2/analysis/ambiq-gpio-board-2026-10-05/pseudocode.md`, `pre-consolidation:g2/analysis/radio-gpio-control-2026-10-05/REPORT.md`
2. MSPI deinit, IOM uninit and CMDQ forced-term all report success without draining or freeing. `pre-consolidation:g2/analysis/ambiq-mspi-lifecycle-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/radio-iom-release-2026-10-05/pseudocode.md`
3. WSF `handlerId&15` aliasing, WSF critical-exit unmasking, and FreeRTOS outer exit forcing BASEPRI to 0. `pre-consolidation:g2/analysis/wsf-radio-handoff-2026-10-05/REPORT.md`, `pre-consolidation:g2/analysis/timer-daemon-wsf-2026-10-05/REPORT.md`
4. `WsfBufFree` has no upper bound when selecting a pool. `pre-consolidation:g2/analysis/wsf-buffer-candidate-20261010/REPORT.md`
5. HCI 0x201C states are copied without a status check. `pre-consolidation:g2/analysis/emulator-upstream-fresh-2026-10-09-1810-source-track/HCI-201C-DATAFLOW-RESULT.md`
6. The LZ4 outer caller hides errors, and the decoder accepts offset 0. `pre-consolidation:g2/analysis/apollo-lz4-source-discriminator-20261009T211300Z/pseudocode.md`
7. The RTC accepts year 100 (BCD `0xA0`) and impossible dates. `pre-consolidation:g2/analysis/rtc-setter-boundaries-20261009-implementation/OWNER-CONTRACT.md`
8. BQ27427 writes the whole byte `0x28` for CC Gain. `pre-consolidation:g2/analysis/bq27427-descriptor-binding-2026-10-09/REPORT.md`
9. IAR `__iar_zero_init3` underflows for lengths 1–3. `pre-consolidation:g2/analysis/iar-runtime-c-candidates-20261010-sol/REPORT.md`
10. The BL MRAM range check ignores address+size, and BL NOR read checks only the start address. `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/integrated-status/DEVICE-INFO-LAYOUT.md`, `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/CONTINUING-SOURCE.md`
11. `elog_output` silently drops ISR-context logs, and level ≥ 6 without a hook never returns. `pre-consolidation:g2/analysis/extended-log-policy-20261010/REPORT.md`
12. Stock audio power differs from pinned upstream in two places: CRYPTO uses index `0x17`, and SPOT failure is ignored. Stock UART also clears the active DMA-busy state, which pinned source does not. `pre-consolidation:g2/analysis/c-implementation-rounds-20261010/REPORT.md`

## 16. Open blockers and unknowns (as last stated)

- **IAR producer and build inputs.** The exact IAR producer (release, DLIB variant, options, ICF, link order) is unknown. IAR 10.10.2 cannot compile without a license token, and the stock candidate is still 9.60.2. `pre-consolidation:g2/analysis/tlsf-main-runtime-boundary-20261010-implementation/REPORT.md`, `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/TOOLING-INSTALL-RESULT.md`
- **EasyLogger output paths.**
  - The fatal callback target is unknown.
  - The 18 `%f` call sites cannot run: no available model executes FP64 at the stock address.
  - The 12 runtime-format producers are unresolved.

  `pre-consolidation:g2/analysis/extended-log-frontier-20261010/REPORT.md`
- **Product data with no source.**
  - FAL partition and device tables.
  - FlashDB DB rows.
  - Print buffer and sink initialisers.
  - Touch CapSense generated config (939 reset bytes).
  - EM9305 ARC QP/C port.
  - GX8002 `.config`.

  `pre-consolidation:g2/analysis/g2-product-source-final-discovery-20261010/REPORT.md`
- **Hardware behaviour not established.** None of these were shown: physical drain or quiescence for MSPI, IOM or CMDQ teardown; real delay timing; IRQ delivery; or power-domain status semantics. `pre-consolidation:g2/analysis/radio-iom-power-prepare-2026-10-05/external-boundary.md`
- **Bootloader.** These remain open:
  - the startup power root `0x41C4B4`
  - 18 callback targets
  - the ROM entries `0x0200FF21`, `0x41` and `0x49`
  - the SBL `[0x400000,0x410000)`, for which no backup exists

  Reading the SBL safely needs a non-reset, read-only debug attach. `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/integrated-status/remaining-providers-current.md`, `pre-consolidation:g2/analysis/bootloader-completion-2026-10-06/READ-ONLY-ACQUISITION.md`
- **Lineage gaps.**
  - The Nema flag-clear block.
  - The TDK driver revision.
  - The exact private Cordio and HAL revisions; stock mixes SDK-5.2 Cordio behaviour with pre-5.2 IOM behaviour.

  `pre-consolidation:g2/analysis/ambiq-520-iar-nema-acquisition-2026-10-09-source-track/LINEAGE-RESULT.md`, `pre-consolidation:g2/analysis/tdk-transport-independent-review-2026-10-09/REPORT.md`, `pre-consolidation:g2/analysis/iom-queue-offset-stock-binding-20261009-implementation/REPORT.md`
