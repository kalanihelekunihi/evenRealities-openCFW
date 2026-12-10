# Multiple stock releases

OpenCFW reproduces one stock G2 release at a time from a single source tree. 2.2.6.10 is the base
release; every later release is carried as a delta on top of it.

## Release inventory

Stock G2 releases in the SybilSight webflasher mirror (`dist/firmware-catalog.json`,
`dist/firmware-updates/source-files/<ver>/`, same set in `firmware-archive/source-files/`), oldest first.
"Changed" lists the payloads that differ from the previous release.

| Release | Apollo app bytes | Changed vs previous | Status |
|---|---:|---|---|
| 2.0.1.14 | 2,471,304 | - | out of scope |
| 2.0.3.20 | 3,069,076 | app, bootloader, touch, box | out of scope |
| 2.0.5.12 | 3,158,460 | app, bootloader, touch | out of scope |
| 2.0.6.14 | 3,184,952 | app, bootloader, touch, box | out of scope |
| 2.0.7.16 | 3,189,152 | app, bootloader | out of scope |
| 2.0.8.20 | 3,276,580 | app, bootloader, codec | out of scope |
| 2.0.9.20 | 3,292,196 | app, bootloader, codec | out of scope |
| 2.1.1.8 | 3,300,528 | app, bootloader, codec | out of scope |
| 2.1.1.12 | 3,306,284 | app, box | out of scope |
| 2.2.0.24 | 3,367,924 | app, touch, box (no bootloader shipped) | out of scope |
| 2.2.4.34 | 3,502,472 | app (no bootloader shipped) | out of scope |
| **2.2.6.10** | 3,523,364 | app (bootloader shipped again) | base, tag `v2.2.6.10` |
| 2.2.7.14 | 3,557,852 | app, bootloader (`__LINE__` only) | in progress |
| 2.2.8.4 | 3,564,696 | app, bootloader | pending |
| 2.2.9.22 | 3,697,252 | app, bootloader, touch | pending |
| 2.2.10.10 | 3,713,852 | app, bootloader | pending |
| 2.3.0.24 | 3,758,688 | app, bootloader | pending |
| 2.3.2.14 | 3,922,604 | app, bootloader | pending |
| 2.4.0.24 | 3,700,068 | app, bootloader, codec | pending |
| 2.4.1.4 | 3,714,760 | app, codec | pending |
| 2.5.0.14 | 3,808,084 | app, codec | pending |

`2.3.0.24-97dcac92482b` in the mirror is a SybilSight custom build of 2.3.0.24, not a stock release.

### Apollo identity for pending 2.4 and 2.5 releases

These values come from the official Apollo app payloads after stripping the
32-byte wrapper. Runtime addresses use app base `0x438000`. Each release
embeds two copies of its git-describe string:

| Release | Git describe | Runtime addresses |
|---|---|---|
| 2.4.0.24 | `master:v2.4.0.24-0-gc0acd6976efe` | `0x778D08`, `0x77B09C` |
| 2.4.1.4 | `master:v2.4.1.4-0-g42facf2b4821` | `0x7892D0`, `0x78B830` |
| 2.5.0.14 | `master:v2.5.0.14-0-gcbe7cec193aa` | `0x790960`, `0x792E80` |

| Release | Build date | Sensor hub time | Main config time | CLI sysinfo time |
|---|---|---|---|---|
| 2.4.0.24 | `Oct 23 2026` | `11:50:51` | `11:50:53` | `11:50:33` |
| 2.4.1.4 | `Nov  5 2026` | `22:32:43` | `22:32:44` | `22:32:26` |
| 2.5.0.14 | `Dec  1 2026` | `16:26:21` | `16:26:39` | `16:26:19` |

The date strings begin at `0x7B4AE8`, `0x7B5EA4`, and `0x7B6318` in
2.4.0.24, `0x7B83DC`, `0x7B9780`, and `0x7B9BE8` in 2.4.1.4, and
`0x7CE9AC`, `0x7CFF0C`, and `0x7D03BC` in 2.5.0.14, in the order
shown above. The embedded source paths use the `s200_ap510b_iar_git` root
in all three images.

### Apollo boundary comparisons through 2.5.0.14

Run `g2/tools/apollo_version_diff.py` on adjacent stock Apollo FWPKs with
`--new-symbols` to seed the next pair. Start with
`g2/symbols/apollo_main-2.3.0.24.tsv` and use these old-image
`--code-end` values:

| Old release | New release | Search cutoff |
|---|---|---|
| 2.3.0.24 | 2.3.2.14 | `0x61BC2E` |
| 2.3.2.14 | 2.4.0.24 | `0x6333BE` |
| 2.4.0.24 | 2.4.1.4 | `0x60BB70` |
| 2.4.1.4 | 2.5.0.14 | `0x60D970` |

The [comparison receipt](../g2/evidence/g2-apollo-release-boundary-comparisons.json)
pins the runtime images and outputs. It counts spans whose bytes occur once
in each image, and records repeated starts and overlaps that need review.
The cutoffs bound the comparison search. Classifications from masked
instructions and gap pairing still need review against the stock bytes and
references before use as function boundaries.

For new comparisons, pass `--exclude-matched-spans` to keep speculative gap
matches and added regions outside spans claimed by earlier matches. The
[overlap audit](../g2/evidence/g2-apollo-release-gap-occupancy.json) records
the result for 2.4.0.24, 2.4.1.4, and 2.5.0.14. Initial relocation matches
can still share addresses or ranges. Omit the flag to reproduce the earlier
comparison receipt.

The [split-body audit](../g2/evidence/g2-apollo-expf-split-body.json) accounts
for 27 of the 37 remaining overlapping rows. In all ten stock releases,
`iar_expf` owns the disjoint spans `[0x43BA98, 0x43BAF2)` and
`[0x43BFD0, 0x43C08E)`. Its branch at `0x43BABA` crosses the intervening
routines. Using the enclosing range as one body produced 21 overlap rows
across the three later comparisons. The other six are shared code through
the aligned `__aeabi_memcpy4` entry and the `op_i` return used by `op_n`.
The [shared-entry audit](../g2/evidence/g2-apollo-shared-entries.json)
accounts for seven more overlaps. The firmware's default ATT callback
table gives distinct addresses for two identical empty callbacks. The
onboarding touch-tips caller identifies its animation getter, while the
later text-stream getter address remains unresolved. Decoded group
descriptors distinguish the EFS and NUS wrappers in 2.5.0.14. The three
other nested ranges are reachable from their enclosing function. The
three ALS return candidates still lack evidence of independent entries.

The stock `iar_expf` routine returned identical bits and set errno in the
same cases across 151 inputs per release. The linked Apollo Cortex-M55
candidate matched all 151 results in an isolated Renode test with zero CPU
fault status. A Cortex-M7 diagnostic build also matched under Unicorn.

## How a release is carried

1. **Diff.** `g2/tools/apollo_version_diff.py` matches every row of the previous release's symbol
   table against the new app image (masked Thumb-2 bytes, call-graph check, layout order and
   instruction similarity) and writes `g2/symbols/versions/<ver>/`: per-function classes, added code
   spans, string changes, the companion-blob comparison and an old -> new address map voted from
   code-identical functions.
2. **Symbols.** The same run writes `g2/symbols/apollo_main-<ver>.tsv` (same columns as
   `apollo_main.tsv`) with every carried name at its new address. Reviewed rows (functions reduced to C
   and verified) live in `g2/symbols/versions/<ver>/named.tsv` and replace the generated rows.
   `apollo_main.tsv` stays the 2.2.6.10 table and is not edited for later releases.
   The 2.4.0.24 through 2.5.0.14 `named.tsv` files carry the callback,
   onboarding, and group-wrapper address corrections from the shared-entry
   audit. Pass the new release's table with `--named` when generating its
   symbol map.
3. **Source.** C stays shared. Where a release changes behaviour, the code is selected at compile time
   with `G2_FW_AT_LEAST(a, b, c, d)` from `g2/src/apollo-main/include/g2_fw_version.h`; identity strings
   (version, git describe, build date and the per-unit `__TIME__` values) come from the same header.
   New functions sit next to the code they extend, inside the version conditional. Names keep the
   2.2.6.10 address suffix convention; comments give the address in each release that differs
   (`2.2.6.10 0x46d836; 2.2.7.14 0x46de9c`).
4. **Build.** `G2_FW_VERSION=<a.b.c.d>` in the environment makes `tools/build/sources.py` add
   `-DG2_FW_VERSION=<code>` to every Apollo-main unit. Unset (or `2.2.6.10`) the argv and the image are
   unchanged, so the 2.2.6.10 build stays byte-identical. A release the header does not know fails to
   compile.
5. **Verify.** Changed and added functions are checked with the stub-patch differential harness against
   the new release's stock image (`DIFFT_STOCK=<new app image>`, `DIFFT_ADDRMAP=<addrmap.tsv>` maps the
   2.2.6.10 address suffixes of stubbed callees; `DIFFT_SYMBOLS` selects the symbol table). Reports are
   copied to `g2/symbols/versions/<ver>/equivalence/`. Boot equivalence uses the same simulator scenarios
   as 2.2.6.10, with the new stock image as the reference.
6. **Tag.** A release is tagged `v<ver>` once its build links clean, is boot-equivalent to stock in the
   simulator, every changed or added function has C (untestable ones listed), and the 2.2.6.10 image
   is still byte-identical.

Log `__LINE__` arguments that move between releases (`changed-const` rows) are listed but not yet
reproduced; they change only the line field of debug log records.
