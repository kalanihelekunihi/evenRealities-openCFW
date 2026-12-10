# Configuring the G2 main application

`make menuconfig` chooses which components of the G2 main application are
built, sets aside dedicated flash and RAM regions, and switches community
components and patches on or off. `make config-check` then tests the result
against what the hardware and the boot path can take.

The stock configuration changes nothing: with no `.config.json`, the generated
manifest builds the same units with the same flags plus one force-included
header that no stock unit reads.

Scope: the Apollo510B main application (`g2-apollo-main`). The bootloader, the
BLE controller, codec, touch and case payloads, and the R1 ring are not
configurable here.

## Commands

| Command | What it does |
| --- | --- |
| `make menuconfig` | Curses editor. Arrows move, Enter or Space changes a value, `c` runs the checks, `s` saves, `q` goes back |
| `make config-show` (`ALL=1`) | Values that differ from stock, or every key |
| `make defconfig` | Back to the stock configuration |
| `make config-check` (`ELF=…`, `STRICT=1`) | All checks. With `ELF` the memory figures are exact for that image; `STRICT` makes warnings fail too |
| `make config-deps` | Every symbol that enabled code still needs from a disabled component |
| `make config-generate` | Writes the build inputs under `build/config/g2/`; refuses when a check fails |
| `make config-build` (`CONFIG_BUILD_OUT=…`) | Generate, compile the main payload, link it, then check the linked image |
| `make config-test` | Unit tests for `tools/config` |
| `make community-list`, `make community-new KIND=… ID=…` | See [`community/README.md`](../community/README.md) |

Without a terminal, use `python3 tools/config/opencfw_config.py set KEY=VALUE`,
`enable ID` and `disable ID`.

Choices are saved in `.config.json` at the repository root (ignored by Git;
override with `OPENCFW_CONFIG=path`). It holds only the values that differ
from stock.

## Files

| Path | Role |
| --- | --- |
| `config/g2/components.json` | Component catalog: which units each component owns, which are essential and why |
| `config/g2/hardware.json` | Every limit the checks enforce, with the repository reference it came from |
| `community/` | Community components and patches |
| `tools/config/` | The tool: `model.py`, `verify.py`, `generate.py`, `tui.py`, `elfinfo.py` |
| `build/config/g2/` | Generated: `sources.json`, `g2-apollo-main.ld`, `opencfw_config.h`, stubs, patched copies, `config-report.json` |

`tools/build/sources.py --manifest` and `tools/build/link_g2_sources.py
--apollo-main-ld` consume the generated manifest and linker script.
`g2/src/sources.json` and `g2/src/apollo-main/link/g2-apollo-main.ld` remain
the only tracked definitions; the generated files are derived from them on
every run.

## Components

A component is a set of units in `g2/src/sources.json`, selected by regular
expressions on the source path. The first matching component in
`components.json` owns the unit.

Components marked essential cannot be disabled. Each records its reason; the
two that matter most for recovery are:

- **OTA update, file transfer and self-recovery.** The bootloader installs
  images that the application staged in NOR flash, and wired recovery also
  runs through the application. An image without this path can never be
  replaced.
- **Watchdog and fault handling.** `board_init` starts the watchdog; without
  the service the temple resets in a loop.

### Disabling a component

Disabling removes the component's units from the build. Other code usually
still refers to it: the UI registry table holds its page callbacks, a CLI
command calls its state machine. `make config-check` finds every such
reference from the symbol tables of the last full build (the *baseline*), and
each component has a policy for them:

- `stub.<id>=error` (default): any remaining reference is an error. Supply
  replacements from a community component that lists them under `provides`.
- `stub.<id>=auto`: the generator writes a function returning 0, or a
  zero-filled object of the original size, for each reference. The image
  links. The callers were written for the real code, so this is reported as a
  warning and is untested on hardware.

Link-time aliases in the manifest (`compose.defsym`) that point into a
disabled component are dropped from the generated manifest and treated the
same way.

The baseline is the newest `report.json` from `make sources` under `build/`
(one or two directories deep), or the path in `baseline.report`. Units newer
than the baseline are not analysed and are counted in the output. Rebuild the
baseline with the stock configuration after large source changes, and build it
for the same `G2_FW_VERSION` as the configured image: symbols differ between
firmware versions. Builds made by `config-build` are never used as a baseline.

## Flash and RAM layout

Fixed by the hardware or the bootloader, and not configurable:

| Range | Owner |
| --- | --- |
| `0x00400000–0x00410000` | Ambiq secure bootloader |
| `0x00410000–0x00438000` | Even bootloader; it jumps to the vector table at `0x00438000` |
| `0x007FE000–0x007FE010` | Bootloader update flag |
| `0x007FF000–0x007FFA00` | BLE bond records |
| `0x2007D000–0x2007FB00` | Main stack; the reset handler sets the stack limit to `0x2007D000` |

Configurable: a dedicated region at the top of the main-image MRAM
(`reserve.MRAM`), DTCM (`reserve.DTCM`) and system SRAM (`reserve.SSRAM`),
plus the named regions community components request. Regions stack downwards
from the top of each memory region. The generated linker script adds one
`NOLOAD` output section per region, exports `__opencfw_<name>_start` and
`_end`, and asserts that the firmware's own use stays below the lowest region.

`reserve.NOR.offset` and `reserve.NOR.size` record a NOR flash range for code
that manages it. They are checked against the known partitions (littlefs,
`kvdb`, `NVdb`) and exported as macros; the firmware does not enforce them.
The first 20 MiB of the NOR device is uncharacterised, so a region there is a
warning.

The FreeRTOS heap (`0x2F000`) and the main stack are not configurable: their
sizes are compiled into units this tool does not rewrite.

## Checks

Errors stop `config-generate` and `config-build`. Warnings do not.

| Area | Error | Warning |
| --- | --- | --- |
| Components | essential component disabled; dependency disabled; reference into a disabled component with `stub=error`; reference that cannot be stubbed; no baseline while components are disabled | component with a recorded risk is disabled; auto stubs in use |
| Flash | image, `.data` image or a dedicated region exceeds the MRAM application area; dedicated region overlaps a fixed range; image larger than the bootloader accepts | less than 2% of a region free |
| RAM | DTCM or SSRAM use runs into a dedicated region | less than 2% free; no linked image to measure |
| Boot (with `ELF=`) | no vector table at `0x00438000`; initial stack pointer outside the main stack; reset vector not a Thumb address inside the image; image linked without a configured region | |
| CPU | community flag that changes CPU, FPU or ABI; task priority outside `1..55`; task stack under 1 KiB; IRQ owned by a stock driver; community heap use above 25% of the heap | IRQ priority that preempts the stock drivers; community heap use above 10% |
| Communications | transport service id, WSF event, UI registry id, TinyFrame type, I2C address or GPIO pad that stock firmware uses; bus wired to a stock device (BLE controller, display, NOR, codec, peer temple); two extensions claiming the same resource; payload above the 4 KiB phone transport limit | GPIO pad that is not in the recovered board table; extra BLE connections |
| Community | missing source; path outside the component; patch that does not apply, adds a file or touches a non-unit | missing license; patch on a unit of a disabled component |

Memory figures before a build are estimates taken from the newest linked
`g2-apollo-main.elf` under `build/` (or `baseline.elf`). `make config-build`
ends with an exact check of the image it linked.

A stock transport service id may be reused by a community component when the
stock component that owns it is disabled.

## What the checks do not cover

- **Behaviour.** A configuration that passes fits in memory and has no
  declared collisions. Whether it boots and runs on a temple is not tested
  here. Check a new configuration in the simulators before any hardware.
- **Undeclared use.** Resource checks read community manifests, not code.
- **Stack depth and CPU time.** No per-task stack analysis or timing budget.
  Stock FreeRTOS heap use is not measured, so the 10% and 25% thresholds for
  community allocations are conservative guesses.
- **Other payloads.** Only `g2-apollo-main` is rebuilt; `config-build` does
  not produce an EVENOTA package.
