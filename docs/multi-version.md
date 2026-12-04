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

`2.3.0.24-97dcac92482b` in the mirror is a SybilSight custom build of 2.3.0.24, not a stock release.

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
