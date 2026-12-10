# SPDX-License-Identifier: MIT
"""Configuration model: component catalog, community tree, saved choices.

Everything here is read-only with respect to the repository sources. The
saved configuration is one JSON file holding only the values that differ from
the defaults.
"""
import hashlib
import json
import os
import re
from pathlib import Path

from elfinfo import Elf

ROOT = Path(__file__).resolve().parents[2]
DEVICE = "g2"
CONFIG_PATH = Path(os.environ.get("OPENCFW_CONFIG", ROOT / ".config.json"))
OUT_DIR = ROOT / "build/config" / DEVICE
COMMUNITY = ROOT / "community"
ID_RE = re.compile(r"^[a-z][a-z0-9-]{1,39}$")
OPTION_RE = re.compile(r"^[A-Z][A-Z0-9_]{0,39}$")
REGION_NAME_RE = re.compile(r"^[a-z][a-z0-9_]{0,31}$")
# Written into every `opencfw_config.py build` output directory. Those builds reflect a
# configuration, so they never serve as the stock baseline.
BUILD_MARKER = ".opencfw-config-build"


def stock_build(path):
    return not any((parent / BUILD_MARKER).is_file() for parent in list(path.parents)[:4])


def num(value):
    """Integers are written as JSON numbers or as "0x..." strings."""
    if isinstance(value, bool):
        raise ValueError(f"not a number: {value!r}")
    if isinstance(value, int):
        return value
    return int(str(value), 0)


def read_json(path):
    return json.loads(Path(path).read_text())


def rel(path):
    path = Path(path)
    return path.relative_to(ROOT).as_posix() if path.is_absolute() and path.is_relative_to(ROOT) else str(path)


class Model:
    def __init__(self, config_path=None):
        self.config_path = Path(config_path) if config_path else CONFIG_PATH
        self.catalog = read_json(ROOT / "config" / DEVICE / "components.json")
        self.hardware = read_json(ROOT / "config" / DEVICE / "hardware.json")
        self.payload = self.catalog["payload"]
        self.manifest_path = ROOT / DEVICE / "src" / "sources.json"
        self.manifest = read_json(self.manifest_path)
        self.components = {c["id"]: c for c in self.catalog["components"]}
        self.community_components, self.community_patches, self.community_errors = load_community()
        self.values = {}
        self.load_errors = []
        if self.config_path.is_file():
            saved = read_json(self.config_path)
            if saved.get("device", DEVICE) != DEVICE:
                self.load_errors.append(f"{rel(self.config_path)} is for device {saved.get('device')!r}")
            self.values = dict(saved.get("values", {}))
        self._symbols = None
        self._units = None
        self._baseline = None

    # --- symbols -----------------------------------------------------------

    def symbols(self):
        """Every configurable value: key -> description."""
        if self._symbols is not None:
            return self._symbols
        out = {}

        def add(key, **spec):
            spec["key"] = key
            out[key] = spec

        for c in self.catalog["components"]:
            essential = bool(c.get("essential"))
            add(f"component.{c['id']}", type="bool", default=c.get("default", True), title=c["title"],
                help=c.get("help", ""), menu=("components", c["category"]), locked=essential,
                locked_reason=c.get("essential_reason", ""), risk_note=c.get("risk_note", ""))
            if not essential:
                add(f"stub.{c['id']}", type="choice", choices=["error", "auto"], default="error",
                    title=f"  when disabled, references into {c['id']}", menu=("components", c["category"]),
                    visible_if=(f"component.{c['id']}", False),
                    help="error: any remaining reference from an enabled unit is a configuration error; "
                         "supply replacements in a community component. auto: generate functions that "
                         "return 0 and zero-filled objects for the remaining references. Auto stubs let "
                         "the image link; they do not make the callers behave correctly.")
        for c in self.community_components.values():
            add(f"community.component.{c['id']}", type="bool", default=bool(c.get("default", False)),
                title=c.get("title", c["id"]), help=c.get("help", ""), menu=("community", "components"),
                source=rel(c["_dir"]))
            for o in c.get("options", []):
                add(f"option.{c['id']}.{o['key']}", type=o.get("type", "string"), default=o.get("default"),
                    choices=o.get("choices"), title=f"  {o['key']}", help=o.get("help", ""),
                    menu=("community", "components"), visible_if=(f"community.component.{c['id']}", True),
                    min=o.get("min"), max=o.get("max"))
        for p in self.community_patches.values():
            add(f"community.patch.{p['id']}", type="bool", default=bool(p.get("default", False)),
                title=p.get("title", p["id"]), help=p.get("help", ""), menu=("community", "patches"),
                source=rel(p["_dir"]))
        for name, region in self.hardware["memory"]["regions"].items():
            if region.get("reservable"):
                add(f"reserve.{name}", type="hex", default=0, min=0, max=num(region["length"]),
                    title=f"Dedicated {name} space (bytes)", menu=("memory",),
                    help=f"Bytes taken from the top of {region['title']} and kept out of the firmware's own "
                         f"allocation. Rounded up to {region['reserve_align']}. The linker exports "
                         f"__opencfw_user_{name.lower()}_start and _end. Community components request "
                         "their own named regions in their manifest.")
        nor = self.hardware["memory"]["nor"]
        add("reserve.NOR.offset", type="hex", default=0, min=0, max=num(nor["size"]), menu=("memory",),
            title="Dedicated NOR flash region: offset",
            help="Device offset of a NOR region the firmware promises not to use. The firmware does not "
                 "enforce this; the value is exported as OPENCFW_CONFIG_NOR_USER_OFFSET for code that "
                 "owns the region.")
        add("reserve.NOR.size", type="hex", default=0, min=0, max=num(nor["size"]), menu=("memory",),
            title="Dedicated NOR flash region: size (0 = none)",
            help="Must be a multiple of the 4 KiB sector and must not overlap a known partition.")
        add("baseline.report", type="string", default="", menu=("analysis",),
            title="Baseline sources report (empty = newest in build/)",
            help="A report.json written by `make sources`. It supplies each unit's size and symbols for "
                 "the dependency and size checks.")
        add("baseline.elf", type="string", default="", menu=("analysis",),
            title="Baseline linked image (empty = newest in build/)",
            help="A linked g2-apollo-main.elf. Its section addresses give the current use of each memory region.")
        self._symbols = out
        return out

    def get(self, key):
        spec = self.symbols()[key]
        if spec.get("locked"):
            return spec["default"]
        return self.values.get(key, spec["default"])

    def visible(self, key):
        spec = self.symbols()[key]
        cond = spec.get("visible_if")
        return cond is None or self.get(cond[0]) == cond[1]

    def set(self, key, value):
        """Validate and store one value. Returns the stored value."""
        spec = self.symbols().get(key)
        if spec is None:
            raise KeyError(f"unknown configuration key: {key}")
        if spec.get("locked"):
            raise ValueError(f"{key} is essential and cannot be changed: {spec.get('locked_reason', '')}")
        kind = spec["type"]
        if kind == "bool":
            if isinstance(value, str):
                if value.lower() not in ("y", "n", "yes", "no", "true", "false", "1", "0", "on", "off"):
                    raise ValueError(f"{key}: expected y or n")
                value = value.lower() in ("y", "yes", "true", "1", "on")
            value = bool(value)
        elif kind in ("int", "hex"):
            value = num(value)
            if spec.get("min") is not None and value < num(spec["min"]):
                raise ValueError(f"{key}: below the minimum {spec['min']}")
            if spec.get("max") is not None and value > num(spec["max"]):
                raise ValueError(f"{key}: above the maximum {spec['max']}")
        elif kind == "choice":
            if value not in spec["choices"]:
                raise ValueError(f"{key}: expected one of {', '.join(spec['choices'])}")
        else:
            value = str(value)
            if any(ch in value for ch in '"\\\n\r'):
                raise ValueError(f"{key}: quotes, backslashes and line breaks are not allowed")
        if value == spec["default"]:
            self.values.pop(key, None)
        else:
            self.values[key] = value
        return value

    def reset(self):
        self.values = {}

    def save(self):
        known = self.symbols()
        values = {k: v for k, v in sorted(self.values.items()) if k in known}
        text = json.dumps({"schema": 1, "device": DEVICE, "values": values}, indent=2) + "\n"
        self.config_path.parent.mkdir(parents=True, exist_ok=True)
        self.config_path.write_text(text)

    def unknown_keys(self):
        return sorted(set(self.values) - set(self.symbols()))

    # --- selections --------------------------------------------------------

    def disabled_components(self):
        return [c for c in self.components if not self.get(f"component.{c}")]

    def enabled_community_components(self):
        return [c for c in self.community_components.values() if self.get(f"community.component.{c['id']}")]

    def enabled_patches(self):
        return [p for p in self.community_patches.values() if self.get(f"community.patch.{p['id']}")]

    def enabled_extensions(self):
        return self.enabled_community_components() + self.enabled_patches()

    # --- unit ownership ----------------------------------------------------

    def units(self):
        """Payload units from the source manifest, each with its owning component."""
        if self._units is None:
            compiled = [(c["id"], [re.compile(p) for p in c["match"]]) for c in self.catalog["components"]]
            self._units = []
            for unit in self.manifest["units"]:
                if unit["payload"] != self.payload:
                    continue
                owner = next((cid for cid, pats in compiled if any(p.search(unit["source"]) for p in pats)),
                             "core-other")
                self._units.append({"source": unit["source"], "component": owner,
                                    "build": unit.get("build", True), "link": unit.get("link", True)})
        return self._units

    def owner_of(self):
        return {u["source"]: u["component"] for u in self.units()}

    # --- memory reservations -----------------------------------------------

    def reservations(self):
        """Dedicated regions, stacked downwards from the top of each memory region.

        Returns (rows, problems); each row is name, region, start, size, owner.
        """
        regions = self.hardware["memory"]["regions"]
        wanted, problems = [], []
        for name, region in regions.items():
            if region.get("reservable") and self.get(f"reserve.{name}"):
                wanted.append((f"user_{name.lower()}", name, self.get(f"reserve.{name}"), "user configuration"))
        for c in self.enabled_community_components():
            for m in c.get("resources", {}).get("memory", []):
                wanted.append((m.get("name", ""), m.get("region", ""), m.get("size", 0), f"community component {c['id']}"))
        rows, tops, seen = [], {}, set()
        for name, region_name, size, owner in wanted:
            region = regions.get(region_name)
            if region is None or not region.get("reservable"):
                problems.append(f"{owner}: memory region {region_name!r} cannot hold a dedicated region")
                continue
            if not REGION_NAME_RE.match(str(name)) or name in seen:
                problems.append(f"{owner}: dedicated region name {name!r} is invalid or already used")
                continue
            try:
                size = num(size)
            except ValueError:
                size = 0
            if size <= 0:
                problems.append(f"{owner}: dedicated region {name} needs a positive size")
                continue
            seen.add(name)
            align = num(region["reserve_align"])
            size = (size + align - 1) // align * align
            top = tops.get(region_name, num(region["origin"]) + num(region["length"]))
            start = top - size
            tops[region_name] = start
            rows.append({"name": name, "region": region_name, "start": start, "size": size, "owner": owner})
        return rows, problems

    def region_table(self):
        """Region -> (origin, length left to the firmware, kind) after reservations."""
        rows, _ = self.reservations()
        out = {}
        for name, region in self.hardware["memory"]["regions"].items():
            taken = sum(r["size"] for r in rows if r["region"] == name)
            out[name] = (num(region["origin"]), num(region["length"]) - taken, region["kind"])
        return out

    # --- baseline build data -----------------------------------------------

    def baseline_report_path(self):
        chosen = self.get("baseline.report")
        if chosen:
            return ROOT / chosen
        return newest(["report.json"], lambda p: (p.parent / DEVICE / self.payload).is_dir() and stock_build(p))

    def baseline_elf_path(self):
        chosen = self.get("baseline.elf")
        if chosen:
            return ROOT / chosen
        return newest([f"{self.payload}.elf", f"{self.payload}/{self.payload}.elf"], stock_build)

    def baseline(self):
        """Per-unit size and symbol data from a sources report, or None."""
        if self._baseline is None:
            path = self.baseline_report_path()
            self._baseline = load_baseline(path, self.payload) if path and path.is_file() else False
        return self._baseline or None


def newest(tails, accept=lambda path: True):
    """Newest build/<dir>/<tail> or build/<dir>/<dir>/<tail>. build/ is large, so nothing deeper is scanned."""
    best, best_time = None, 0.0

    def consider(directory):
        nonlocal best, best_time
        for tail in tails:
            path = Path(directory) / tail
            try:
                mtime = path.stat().st_mtime
            except OSError:
                continue
            if (mtime, str(path)) > (best_time, str(best)) and accept(path):
                best, best_time = path, mtime

    try:
        for entry in os.scandir(ROOT / "build"):
            if not entry.is_dir(follow_symlinks=False):
                continue
            consider(entry.path)
            try:
                for child in os.scandir(entry.path):
                    if child.is_dir(follow_symlinks=False):
                        consider(child.path)
            except OSError:
                pass
    except OSError:
        return None
    return best


def load_baseline(report_path, payload):
    """Unit footprints and symbols, cached beside the generated files."""
    digest = hashlib.sha256(report_path.read_bytes()).hexdigest()
    cache = OUT_DIR / "cache" / f"baseline-{digest[:16]}.json"
    if cache.is_file():
        return read_json(cache)
    report = read_json(report_path)
    device = report.get("devices", {}).get(DEVICE)
    if not device:
        return None
    if device.get("manifest", f"{DEVICE}/src/sources.json") != f"{DEVICE}/src/sources.json":
        raise ValueError(f"{rel(report_path)} was built from a generated manifest; the baseline must be a "
                         "stock `make sources` build")
    units = {}
    for row in device["units"]:
        if row["payload"] != payload or row.get("returncode") != 0:
            continue
        obj = Path(row["object"])
        if not obj.is_file():
            continue
        elf = Elf(obj)
        symbols = elf.symbols()
        units[row["source"]] = {
            "link": row.get("link", True), **elf.footprint(),
            "defined": {n: [kind, size] for n, (defined, kind, size, _weak) in symbols.items() if defined},
            "undefined": sorted(n for n, s in symbols.items() if not s[0]),
        }
    data = {"report": rel(report_path), "report_sha256": digest, "units": units,
            "manifest_sha256": device.get("manifest_sha256")}
    cache.parent.mkdir(parents=True, exist_ok=True)
    cache.write_text(json.dumps(data))
    return data


def load_community():
    """community/components/*/component.json and community/patches/*/patch.json."""
    components, patches, errors = {}, {}, []
    for kind, filename, store in (("components", "component.json", components), ("patches", "patch.json", patches)):
        base = COMMUNITY / kind
        if not base.is_dir():
            continue
        for directory in sorted(p for p in base.iterdir() if p.is_dir()):
            path = directory / filename
            if not path.is_file():
                errors.append(f"{rel(directory)}: missing {filename}")
                continue
            try:
                data = read_json(path)
            except ValueError as error:
                errors.append(f"{rel(path)}: invalid JSON: {error}")
                continue
            if not isinstance(data, dict) or data.get("id") != directory.name or not ID_RE.match(directory.name):
                errors.append(f"{rel(path)}: \"id\" must equal the directory name, lower-case letters, digits and '-'")
                continue
            if data.get("device", DEVICE) != DEVICE:
                continue
            if data["id"] in components or data["id"] in patches:
                errors.append(f"{rel(path)}: id {data['id']!r} is used by both a component and a patch")
                continue
            data["_dir"] = directory
            data["_kind"] = "component" if kind == "components" else "patch"
            store[data["id"]] = data
    return components, patches, errors
