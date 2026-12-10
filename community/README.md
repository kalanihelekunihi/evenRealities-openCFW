# Community components and patches

Code that is not part of the reconstructed firmware lives here. Nothing in this
folder is built unless it is switched on in `make menuconfig`, and enabling it
never modifies `g2/src`: the build works from generated copies under
`build/config/g2/`.

```
community/
├── components/<id>/component.json   new source files, options and resource claims
│                    *.c, *.S, headers
└── patches/<id>/patch.json          changes to existing core units
                 0001-*.patch
```

Only the G2 main application (`g2-apollo-main`) is configurable today.

## Quick start

```sh
make community-new KIND=component ID=my-widget   # scaffold community/components/my-widget
make menuconfig                                   # Community components -> [*] my-widget
make config-check                                 # hardware and dependency checks
make config-build                                 # compile, link, check the linked image
```

`make community-list` shows what is present and whether it is enabled. To
remove something, disable it and delete its directory, or run
`python3 tools/config/opencfw_config.py community remove <id> --yes`.

## Components

`component.json`:

| Field | Meaning |
| --- | --- |
| `id` | Must equal the directory name: lower-case letters, digits, `-` |
| `title`, `help` | Shown in the menu |
| `license`, `author` | A missing license is reported as a warning |
| `default` | Whether the component starts enabled (keep `false`) |
| `sources` | `.c` / `.S` files inside the directory. Compiled with the stock main-application flags (Cortex-M55 without MVE, hard-float FPv5-D16, `-O2`, `-ffreestanding`) |
| `include_dirs` | Directories inside the component added with `-I` |
| `flags` | Extra compiler flags. Anything that changes the CPU, FPU or ABI is rejected |
| `depends`, `conflicts` | Ids of core components, community components or patches |
| `provides` | Symbols this component defines in place of a disabled core component |
| `options` | `{key, type, default, help}` with type `bool`, `int`, `hex`, `string` or `choice`; exported as `OPENCFW_CONFIG_<ID>_<KEY>` |
| `init` | `{function, priority}`: called from `opencfw_community_init()`, lowest priority first |
| `resources` | What the component uses on the device, checked against `config/g2/hardware.json` (below) |

`build/config/g2/opencfw_config.h` is force-included in every main-application
unit. It defines `OPENCFW_CONFIG_<COMPONENT>` (1 or 0) for every core
component, `OPENCFW_CONFIG_COMMUNITY_<ID>`, the options of enabled components
and the address and size of every dedicated region.

### Init hooks

`opencfw_community_init()` is generated on every build, but the core firmware
does not call it. The `community-init-hook` patch adds that call at the end of
the stock init table, in `main()` before the scheduler starts. A component with
an `init` entry should list `community-init-hook` under `depends`. Create tasks
and timers in the hook; do not block or wait on other tasks.

### Resources

```json
"resources": {
  "tasks": [{"name": "widget", "stack_bytes": 2048, "priority": 8}],
  "heap_bytes": 4096,
  "memory": [{"name": "widget_store", "region": "MRAM", "size": 8192}],
  "irq": [{"number": 60, "priority": 5}],
  "gpio": [12],
  "i2c": [{"bus": 4, "address": "0x20"}],
  "buses": ["IOM1"],
  "ble": {"pb_services": ["0x92"], "wsf_events": ["0xD0"], "max_payload": 512, "connections": 0},
  "ui_apps": ["0x120"],
  "tinyframe_types": ["0x0200"]
}
```

Declare everything the code touches. The checks only know what the manifest
says; an undeclared GPIO or service id is not detected.

`memory` asks for a dedicated region in `MRAM`, `DTCM` or `SSRAM`. The linker
places the input section `.opencfw_region.<name>` there and exports
`__opencfw_<name>_start` / `__opencfw_<name>_end`. Dedicated regions are not
loaded from the image and not cleared at startup. An MRAM region is outside
the OTA image, so its content survives a firmware update; writing it needs the
MRAM programming routine, not a plain store.

## Patches

A patch changes existing core units. `patch.json` has the same `id`, `title`,
`help`, `license`, `default`, `depends`, `conflicts` and `resources` fields,
plus `patches`: unified diffs with repository-relative paths (`git diff`
format), applied in order.

To turn a local edit into a patch:

```sh
make community-new KIND=patch ID=my-fix
# edit files under g2/src
python3 tools/config/opencfw_config.py community capture my-fix g2/src/apollo-main/app/some-dir
git restore g2/src/apollo-main/app/some-dir      # the patch now carries the change
```

`capture` stores `git diff HEAD` for the given paths, staged and unstaged, and
leaves the working tree alone. Name the paths you changed; with none it takes
every uncommitted change under `g2/src`.

Limits:

- A patch may change only files that are `g2-apollo-main` units in
  `g2/src/sources.json`. Headers cannot be patched; put shared declarations in
  a component and include them.
- A patch may not add or delete files. New files belong in a component.
- Patches apply with no fuzz. When the core file changes underneath a patch,
  `make config-check` reports that it no longer applies.

## What gets checked

`make config-check` runs before anything is generated; an error stops the
build. See [`docs/menuconfig.md`](../docs/menuconfig.md) for the full list.
Passing the checks means the image fits and the declared resources do not
collide. It does not mean the image works on a temple: nothing here has been
validated on hardware, and a temple that does not boot far enough to take an
OTA cannot be recovered over the air.
