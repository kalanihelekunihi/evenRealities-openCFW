# Stock 2.2.6.10 -> 2.2.7.14 (Apollo main and companion blobs)

Release notes (Even Realities): "Enhanced Bluetooth connection stability and Teleprompt AI noise
reduction; fixed Teleprompt Remote Control and earlier-version firmware update failures in specific
scenarios." Stock build date `Jul 28 2026`, git `master:v2.2.7.14-0-g16d553c39e8a`.

Inputs (never tracked): `ota_s200_firmware_ota.bin` of each release from the SybilSight webflasher
mirror (`dist/firmware-updates/source-files/<ver>/`); the app image is the payload minus its 32-byte
header, run at `0x00438000`. 2.2.6.10 app sha256 `19044a72...0ba9701`, 2.2.7.14 app sha256
`9732b98f...bf905b6`.

Regenerate:

```sh
W=<webflasher>/dist/firmware-updates/source-files
python3 g2/tools/apollo_version_diff.py --old-ota $W/2.2.6.10/ota_s200_firmware_ota.bin \
    --new-ota $W/2.2.7.14/ota_s200_firmware_ota.bin --symbols g2/symbols/apollo_main.tsv \
    --out-dir build/vdiff/2.2.7.14 --new-version 2.2.7.14 \
    --new-symbols g2/symbols/apollo_main-2.2.7.14.tsv --named g2/symbols/versions/2.2.7.14/named.tsv
cp build/vdiff/2.2.7.14/{functions,added,strings,addrmap}.tsv build/vdiff/2.2.7.14/summary.json g2/symbols/versions/2.2.7.14/
```

## Files

| File | Content |
|---|---|
| `functions.tsv` | every 2.2.6.10 symbol row: class, 2.2.7.14 address/size, similarity, note |
| `added.tsv` | 2.2.7.14 code bodies with no 2.2.6.10 counterpart (merged spans) |
| `strings.tsv` | NUL-terminated strings (>= 6 chars) removed / added |
| `addrmap.tsv` | 24,030 old -> new addresses (code, rodata, RAM) voted from code-identical functions; `rival_votes` > 0 on 9 rows only |
| `named.tsv` | reviewed 2.2.7.14 rows (reduced to C and difft-verified) that override generated rows |
| `components.json` | bootloader / codec / touch / box / EM9305 comparison and a rodata chunk census |
| `equivalence/` | difft specs and reports run against the 2.2.7.14 stock image |

Classes: `unchanged` (same bytes, same address), `moved` (same bytes after masking relocations; call
targets map to the matched callees), `moved-ref` (same masked bytes, a reference could not be
confirmed), `changed-const` (same instruction stream, only `mov`/`movw` immediates differ: almost all
are `__LINE__` arguments of log calls), `changed`, `removed`.

## Summary

| | count |
|---|---:|
| 2.2.6.10 code functions | 9,620 |
| unchanged + moved (+ moved-ref) | 8,964 |
| changed-const (log line numbers; 36 also other small constants) | 325 |
| changed | 254 (117,552 bytes in 2.2.6.10) |
| removed | 77 |
| added bodies | 110 spans, 34,104 bytes |
| strings | 262 added, 155 removed |
| rodata (256-byte chunks of 2.2.6.10 found verbatim) | 5,810 of 6,554 |

Other payloads: codec, touch, box and EM9305 are byte-identical. The bootloader differs in 10 bytes, all
`__LINE__` immediates in `check_and_create_directories` (no behaviour change).

Functional themes (from the added strings and the changed modules): BLE bond database hardening
(AppDb NVM persist/verify/rewrite, duplicate identity removal, MIC-failure tracking, LTK request
handling, DLE deferral until encryption), ANCS attribute parsing bounds checks, ring CCCD write retry,
teleprompt rework (`teleprompt_page_data` replaced by `teleprompt_line_cache` + `teleprompt_line_view`),
OTA file-system health probe/heal, npm1300 NTC fault recovery, a CLI deep-sleep test switch, and
version/date strings.

### Largest changed modules

| module (2.2.6.10 TSV) | changed | changed bytes (2.2.7.14) | removed | log-line/const only |
|---|---:|---:|---:|---:|
| first-party | 20 | 16322 | 0 | 12 |
| g2-ota-service | 9 | 10110 | 0 | 8 |
| g2-app-ble-central | 10 | 8244 | 1 | 20 |
| g2-sync-interface-api | 8 | 5914 | 0 | 4 |
| g2-imu-icm45608 | 6 | 5374 | 0 | 10 |
| g2-npmx-main-driver | 7 | 4406 | 0 | 17 |
| g2 | 26 | 4294 | 32 | 0 |
| g2-navigation-data-handler | 1 | 4232 | 0 | 0 |
| g2-teleprompt-ui | 11 | 4220 | 5 | 11 |
| g2-service-codec-host | 9 | 3906 | 0 | 14 |
| g2-app-ble-discovery | 1 | 3180 | 0 | 1 |
| g2-app-connect-params | 2 | 2816 | 0 | 8 |
| g2-app-ble-startup | 2 | 2664 | 0 | 2 |
| g2-app-ble-peripheral | 3 | 2602 | 1 | 15 |
| iar-dlib | 1 | 2594 | 0 | 0 |
| g2-menu-page | 1 | 2546 | 0 | 0 |
| ambiqsuite-ancc-profile | 6 | 2290 | 0 | 7 |
| g2-cli-commands | 2 | 2194 | 3 | 0 |
| g2-even-ai | 1 | 2180 | 0 | 0 |
| g2-silent-mode | 3 | 2086 | 1 | 2 |
| g2-als | 8 | 2032 | 0 | 4 |
| g2-service-touch-dfu | 1 | 1988 | 0 | 10 |
| g2-uled-jbd4010 | 6 | 1928 | 0 | 4 |
| cordio | 17 | 1848 | 7 | 0 |
| g2-teleprompt-fsm | 3 | 1602 | 0 | 5 |
| g2-displaydrv-manager | 7 | 1536 | 1 | 6 |
| g2-sync-framework | 5 | 1400 | 0 | 29 |
| ring | 2 | 1396 | 0 | 3 |
| g2-box-uart-mgr | 2 | 1292 | 0 | 0 |
| g2-pb-service-notification | 3 | 1092 | 0 | 6 |

| 2.2.7.14 start | size |
|---|---:|
| 0x0059137A | 5158 |
| 0x004B9938 | 4040 |
| 0x004BA910 | 2608 |
| 0x0047AB68 | 1532 |
| 0x00590198 | 1508 |
| 0x00446A5A | 1278 |
| 0x005160C2 | 982 |
| 0x0046E748 | 958 |
| 0x00479766 | 904 |
| 0x004C3844 | 784 |
| 0x00545844 | 776 |
| 0x0053AA7C | 610 |
| 0x0047CB04 | 496 |
| 0x0047BA70 | 404 |
| 0x004B5BC4 | 378 |

## Reduction status

Reduced to C and verified against the 2.2.7.14 stock code (see `named.tsv`, `equivalence/`):

- identity strings (`g2_fw_version.h`: version, git describe, build date and the three per-unit
  `__TIME__` strings) at every site the 2.2.6.10 tree has one;
- `task_deepsleep_disable_set` 0x46DE36, `task_deepsleep_disable_get` 0x46DE96 (added) and
  `am_freertos_sleep` 0x46DE9C (changed): difft `v22714-a` EQUIVALENT 360/360, 3/3 mutants killed.

Everything else in `functions.tsv` with class `changed`/`removed` and every span in `added.tsv` is
still to be reduced; `changed-const` rows are log `__LINE__` arguments, not reproduced yet.

## Checkpoint verification (2026-12-03)

- `G2_FW_VERSION=2.2.7.14` build links (2720 units, same 19 unresolved as base, 3,652,564 bytes).
- Renode match + dfu-mismatch boots, stock 2.2.7.14 vs OpenCFW-2.2.7.14: identical HCI host
  packet sequence (58 packets), identical display frames (sha256 0c5cc90b…), 0 faults/aborts in
  either. The only deltas (OTA pointer at 0.01 s, AudioADC pwrctrl read count, end PC) are the
  same deltas the 2.2.6.10 stock-vs-OpenCFW pair already shows.
- Not yet tagged: 254 changed / 77 removed functions, 110 added spans (34,104 bytes), 325
  changed-const (__LINE__) functions and the 10 bootloader __LINE__ bytes remain unreduced.
