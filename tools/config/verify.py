# SPDX-License-Identifier: MIT
"""Check a configuration against what the G2 hardware and boot path can take.

Each finding has a level:
  error    the image would not build, would not boot, or could not be replaced
  warning  builds, but behaviour on hardware is untested or margins are thin
  info     numbers worth knowing
Limits come from config/g2/hardware.json, which cites the reference for each.
"""
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

from elfinfo import Elf, region_usage
from model import OPTION_RE, ROOT, num, rel

SOURCE_SUFFIXES = (".c", ".S", ".s")
PATCH_FILE_RE = re.compile(r"^\+\+\+ (?:b/)?(\S+)", re.M)
PATCH_OLD_RE = re.compile(r"^--- (\S+)", re.M)


class Findings:
    def __init__(self):
        self.rows = []

    def add(self, level, area, message, detail=None):
        self.rows.append({"level": level, "area": area, "message": message, "detail": detail or []})

    def error(self, area, message, detail=None):
        self.add("error", area, message, detail)

    def warning(self, area, message, detail=None):
        self.add("warning", area, message, detail)

    def info(self, area, message, detail=None):
        self.add("info", area, message, detail)

    def count(self, level):
        return sum(r["level"] == level for r in self.rows)


def kib(value):
    return f"{value / 1024:,.1f} KiB"


# --- dependency analysis ------------------------------------------------------

def dependency_analysis(model):
    """Which symbols enabled units still need from disabled components.

    Uses the per-unit symbol tables of the baseline build. Returns None
    without a baseline.
    """
    base = model.baseline()
    if not base:
        return None
    owner = model.owner_of()
    disabled = set(model.disabled_components())
    aliases = model.manifest["payloads"][model.payload].get("compose", {}).get("defsym", {})
    linked = {s: u for s, u in base["units"].items() if u["link"] and s in owner}

    def resolve(units):
        defined = set()
        for u in units.values():
            defined.update(u["defined"])
        changed = True
        while changed:
            changed = False
            for alias, target in aliases.items():
                if alias not in defined and target in defined:
                    defined.add(alias)
                    changed = True
        return defined

    all_defined = resolve(linked)
    baseline_unresolved = {s for u in linked.values() for s in u["undefined"]} - all_defined
    enabled = {s: u for s, u in linked.items() if owner[s] not in disabled}
    provided = {s for c in model.enabled_community_components() for s in c.get("provides", [])}
    enabled_defined = resolve(enabled) | provided
    definer = {}
    for source, u in linked.items():
        for name, (kind, size) in u["defined"].items():
            definer.setdefault(name, (owner[source], kind, size))
    for alias, target in aliases.items():
        if target in definer:
            definer.setdefault(alias, definer[target])
    missing = {}
    for source, u in enabled.items():
        for name in u["undefined"]:
            if name in enabled_defined or name in baseline_unresolved:
                continue
            row = missing.setdefault(name, {"symbol": name, "users": [], "component": None, "kind": "other", "size": 0})
            row["users"].append(source)
            if name in definer:
                row["component"], row["kind"], row["size"] = definer[name]
    freed = {"flash": 0, "data": 0, "bss": 0, "units": 0}
    per_component = {}
    for source, u in linked.items():
        acc = per_component.setdefault(owner[source], {"flash": 0, "data": 0, "bss": 0, "units": 0})
        for key in ("flash", "data", "bss"):
            acc[key] += u[key]
        acc["units"] += 1
        if owner[source] in disabled:
            for key in ("flash", "data", "bss"):
                freed[key] += u[key]
            freed["units"] += 1
    manifest_units = {u["source"] for u in model.units() if u["build"] and u["link"]}
    # Link-time aliases (compose --defsym) whose target only a disabled component defines.
    dead_aliases = sorted(a for a, t in aliases.items() if t in all_defined and t not in enabled_defined)
    return {"dead_aliases": dead_aliases, "missing": sorted(missing.values(), key=lambda r: (str(r["component"]), r["symbol"])),
            "freed": freed, "per_component": per_component,
            "not_in_baseline": sorted(manifest_units - set(linked)),
            "report": base["report"]}


def check_components(model, f):
    for key in model.unknown_keys():
        f.warning("config", f"{rel(model.config_path)} sets {key}, which no longer exists; it is ignored")
    for message in model.load_errors:
        f.error("config", message)
    for message in model.community_errors:
        f.warning("community", message)
    for cid, c in model.components.items():
        key = f"component.{cid}"
        if c.get("essential") and model.values.get(key) is False:
            f.error("components", f"{c['title']} ({cid}) is essential and stays enabled",
                    [c.get("essential_reason", "")])
    disabled = model.disabled_components()
    for cid in model.components:
        if cid in disabled:
            continue
        for dep in model.components[cid].get("depends", []):
            if dep in disabled:
                f.error("components", f"{cid} needs {dep}, which is disabled")
    for cid in disabled:
        note = model.components[cid].get("risk_note")
        if note:
            f.warning("components", f"{model.components[cid]['title']} is disabled: {note}")
    if not disabled:
        return
    analysis = dependency_analysis(model)
    if analysis is None:
        f.error("components", "Components are disabled but no baseline build was found, so the references into "
                "them cannot be resolved",
                ["Run `make sources SOURCES_OUT=build/<fresh-dir>` once with the stock configuration, or set baseline.report."])
        return
    by_component = {}
    for row in analysis["missing"]:
        by_component.setdefault(row["component"], []).append(row)
    for cid, rows in sorted(by_component.items(), key=lambda kv: str(kv[0])):
        detail = [f"{r['symbol']} ({r['kind']}) used by {r['users'][0]}"
                  + (f" and {len(r['users']) - 1} more" if len(r["users"]) > 1 else "") for r in rows[:12]]
        if len(rows) > 12:
            detail.append(f"... {len(rows) - 12} more; `make config-deps` lists all of them")
        if cid is None:
            f.error("components", f"{len(rows)} referenced symbols have no definition in the baseline build", detail)
        elif model.get(f"stub.{cid}") == "auto":
            unknown = [r for r in rows if r["kind"] == "other" or (r["kind"] == "object" and not r["size"])]
            f.warning("components", f"{cid} is disabled; {len(rows)} references into it get generated "
                      "return-0 / zero-filled stubs. Callers were written for the real code: untested on hardware", detail)
            if unknown:
                f.error("components", f"{cid}: {len(unknown)} referenced symbols have no known type or size and "
                        "cannot be stubbed automatically", [r["symbol"] for r in unknown[:12]])
        else:
            f.error("components", f"{cid} is disabled but enabled code still references {len(rows)} of its symbols",
                    detail + [f"Set stub.{cid}=auto, or provide replacements from a community component (\"provides\")."])
    freed = analysis["freed"]
    f.info("components", f"Disabled components hold {freed['units']} units: up to {kib(freed['flash'] + freed['data'])} "
           f"of MRAM and {kib(freed['data'] + freed['bss'])} of RAM before section garbage collection",
           [f"baseline: {analysis['report']}"])
    if analysis["not_in_baseline"]:
        f.info("components", f"{len(analysis['not_in_baseline'])} manifest units are newer than the baseline build "
               "and were not analysed")


# --- community manifests --------------------------------------------------------

def inside(base, relative):
    try:
        path = (base / relative).resolve()
    except (OSError, ValueError):
        return None
    return path if path.is_relative_to(base.resolve()) else None


def patch_targets(text):
    """Files a unified diff changes, and whether it creates or deletes any."""
    olds = PATCH_OLD_RE.findall(text)
    news = PATCH_FILE_RE.findall(text)
    return [n for n in news if n != "/dev/null"], "/dev/null" in olds or "/dev/null" in news


def apply_patches(model, destination, patches=None):
    """Copy every patched unit under `destination` and apply the enabled patches.

    Returns ({unit source: patched path}, problems). The repository tree is
    never modified.
    """
    unit_sources = {u["source"] for u in model.units()}
    problems, patched = [], {}
    for p in (patches if patches is not None else model.enabled_patches()):
        for name in p.get("patches", []):
            path = inside(p["_dir"], name)
            if path is None or not path.is_file():
                problems.append(f"patch {p['id']}: missing file {name}")
                continue
            targets, creates = patch_targets(path.read_text(errors="replace"))
            if creates:
                problems.append(f"patch {p['id']}: {name} adds or deletes a file; new files belong in a community component")
                continue
            if not targets:
                problems.append(f"patch {p['id']}: {name} is not a unified diff with repository-relative paths")
                continue
            bad = [t for t in targets if t not in unit_sources]
            if bad:
                problems.append(f"patch {p['id']}: {name} changes {bad[0]}, which is not a {model.payload} unit in "
                                "sources.json (headers and other payloads cannot be patched)")
                continue
            for target in targets:
                copy = destination / target
                if target not in patched:
                    copy.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(ROOT / target, copy)
                    patched[target] = copy
            result = subprocess.run(["patch", "-p1", "-s", "-N", "-F0", "-d", str(destination), "-i", str(path)],
                                    capture_output=True, text=True)
            if result.returncode:
                first = (result.stdout + result.stderr).strip().splitlines()[:3]
                problems.append(f"patch {p['id']}: {name} does not apply to the current sources: " + " | ".join(first))
    for junk in list(destination.rglob("*.orig")) + list(destination.rglob("*.rej")):
        junk.unlink()
    return patched, problems


def check_community(model, f):
    owner = model.owner_of()
    disabled = set(model.disabled_components())
    enabled_ids = {e["id"] for e in model.enabled_extensions()}
    all_ids = set(model.community_components) | set(model.community_patches)
    for e in model.enabled_extensions():
        label = f"{e['_kind']} {e['id']}"
        for dep in e.get("depends", []):
            if dep in model.components:
                if dep in disabled:
                    f.error("community", f"{label} needs the {dep} component, which is disabled")
            elif dep in all_ids:
                if dep not in enabled_ids:
                    f.error("community", f"{label} needs community {dep}, which is disabled")
            else:
                f.error("community", f"{label} depends on unknown component {dep!r}")
        for other in e.get("conflicts", []):
            if other in enabled_ids or (other in model.components and other not in disabled):
                f.error("community", f"{label} conflicts with {other}, which is enabled")
        if not e.get("license"):
            f.warning("community", f"{label} declares no license")
    for c in model.enabled_community_components():
        label = f"component {c['id']}"
        if c.get("payload", model.payload) != model.payload:
            f.error("community", f"{label}: only the {model.payload} payload is configurable")
        sources = c.get("sources", [])
        if not sources:
            f.warning("community", f"{label} lists no sources")
        for name in sources:
            path = inside(c["_dir"], name)
            if path is None or not path.is_file() or path.suffix not in SOURCE_SUFFIXES:
                f.error("community", f"{label}: source {name!r} must be an existing .c or .S file inside its directory")
        for name in c.get("include_dirs", []):
            path = inside(c["_dir"], name)
            if path is None or not path.is_dir():
                f.error("community", f"{label}: include directory {name!r} must exist inside its directory")
        for o in c.get("options", []):
            if not OPTION_RE.match(str(o.get("key", ""))) or o.get("type", "string") not in ("bool", "int", "hex", "string", "choice"):
                f.error("community", f"{label}: option {o.get('key')!r} needs an upper-case key and a type of bool, int, hex, string or choice")
        init = c.get("init")
        if init and not re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", str(init.get("function", ""))):
            f.error("community", f"{label}: init.function must be a C identifier")
    with tempfile.TemporaryDirectory() as scratch:
        patched, problems = apply_patches(model, Path(scratch))
    for problem in problems:
        f.error("community", problem)
    for target in patched:
        if owner.get(target) in disabled:
            f.warning("community", f"a patch changes {target}, but its component {owner[target]} is disabled")
    if patched:
        f.info("community", f"{len(patched)} core units are replaced by patched copies",
               sorted(patched)[:12])


# --- memory -----------------------------------------------------------------------

def check_memory(model, f, elf_path=None):
    hw = model.hardware["memory"]
    rows, problems = model.reservations()
    for problem in problems:
        f.error("memory", problem)
    regions = model.region_table()
    for name, (origin, length, _kind) in regions.items():
        if length <= 0:
            f.error("memory", f"Dedicated regions take all of {name}")
    for r in rows:
        f.info("memory", f"Dedicated region {r['name']}: {r['region']} 0x{r['start']:08X}..0x{r['start'] + r['size']:08X} "
               f"({kib(r['size'])}) for {r['owner']}")
        for fixed in hw["fixed"]:
            if r["start"] < num(fixed["end"]) and num(fixed["start"]) < r["start"] + r["size"]:
                f.error("memory", f"Dedicated region {r['name']} overlaps {fixed['name']}: {fixed['rule']}")
    offset, size = model.get("reserve.NOR.offset"), model.get("reserve.NOR.size")
    nor = hw["nor"]
    if size:
        sector = num(nor["sector"])
        if offset % sector or size % sector:
            f.error("memory", f"The dedicated NOR region must be aligned to the {sector}-byte sector")
        if offset + size > num(nor["size"]):
            f.error("memory", "The dedicated NOR region runs past the end of the 32 MiB device")
        for part in nor["partitions"]:
            if offset < num(part["end"]) and num(part["start"]) < offset + size:
                if part["known"]:
                    f.error("memory", f"The dedicated NOR region overlaps {part['name']}")
                else:
                    f.warning("memory", f"The dedicated NOR region lies in the {part['name']} area. Its stock use "
                              "is not known; OTA staging or resources may already live there")
    elif offset:
        f.warning("memory", "reserve.NOR.offset is set but reserve.NOR.size is 0, so no NOR region is reserved")

    exact = elf_path is not None
    source = Path(elf_path) if exact else model.baseline_elf_path()
    if not source or not source.is_file():
        if exact:
            f.error("memory", f"Linked image not found: {elf_path}")
            return
        stock = model.hardware["ota"]["stock_main_image_bytes"]
        capacity = regions["MRAM"][1]
        f.warning("memory", "No linked image found, so RAM use is unknown and MRAM use is taken from the stock image",
                  ["Run `make config-build`, then `make config-check` again for exact figures."])
        report_region(f, "MRAM", stock, capacity, hw, exact=False)
        return
    elf = Elf(source)
    usage = region_usage(elf, regions)
    label = "exact, from" if exact else "estimate, from baseline"
    f.info("memory", f"Region use is {label} {rel(source)}")
    for name, (origin, capacity, _kind) in regions.items():
        if name == "STACK":
            continue
        report_region(f, name, usage[name], capacity, hw, exact)
    image = usage["MRAM"]
    limit = model.hardware["ota"]["max_main_image_bytes"]
    if image > limit:
        f.error("memory", f"Main image is {image:,} bytes; the bootloader partition ends at {limit:,}")
    if exact:
        check_vectors(model, f, elf, usage)
        symbols = elf.symbols()
        for r in rows:
            if f"__opencfw_{r['name']}_start" not in symbols:
                f.error("memory", f"The image was not linked with the dedicated region {r['name']}; "
                        "run `make config-build` after changing the layout")


def report_region(f, name, used, capacity, hw, exact):
    if capacity <= 0:
        return
    free = capacity - used
    text = f"{name}: {used:,} of {capacity:,} bytes used, {free:,} free ({100 * used / capacity:.1f}%)"
    if free < 0:
        f.error("memory", text + ("" if exact else " (the dedicated regions overlap space the firmware uses today)"))
    elif free < capacity * hw["warn_free_fraction"]:
        f.warning("memory", text + ": little headroom left")
    else:
        f.info("memory", text)


def check_vectors(model, f, elf, usage):
    """The bootloader jumps through the vector table at the start of the image."""
    regions = model.hardware["memory"]["regions"]
    origin = num(regions["MRAM"]["origin"])
    head = elf.read(origin, 8)
    if head is None:
        f.error("boot", f"No loadable bytes at 0x{origin:08X}: the bootloader would find no vector table")
        return
    sp, reset = int.from_bytes(head[:4], "little"), int.from_bytes(head[4:], "little")
    stack_lo = num(regions["STACK"]["origin"])
    stack_hi = stack_lo + num(regions["STACK"]["length"])
    if not stack_lo < sp <= stack_hi or sp % 8:
        f.error("boot", f"Initial stack pointer 0x{sp:08X} is outside the main stack 0x{stack_lo:08X}..0x{stack_hi:08X}")
    if not reset & 1 or not origin <= reset < origin + usage["MRAM"]:
        f.error("boot", f"Reset vector 0x{reset:08X} is not a Thumb address inside the image")
    f.info("boot", f"Vector table at 0x{origin:08X}: SP 0x{sp:08X}, reset 0x{reset:08X}")


# --- CPU, RTOS and communications -------------------------------------------------

def stock_ui_apps():
    path = ROOT / "g2/src/apollo-main/system/ui-registry/ui_registry_table.c"
    if not path.is_file():
        return set()
    return {int(m, 16) for m in re.findall(r"\{\s*0x([0-9a-fA-F]+)u\s*,", path.read_text())}


def numbers(values, label, f, who):
    out = []
    for v in values or []:
        try:
            out.append(num(v))
        except (ValueError, TypeError):
            f.error("community", f"{who}: {label} {v!r} is not a number")
    return out


def check_cpu_and_comms(model, f):
    cpu, comms = model.hardware["cpu"], model.hardware["comms"]
    rtos, ble = cpu["rtos"], comms["ble"]
    disabled = set(model.disabled_components())
    heap = 0
    claims = {}

    def claim(kind, value, who, text):
        other = claims.setdefault((kind, value), who)
        if other != who:
            f.error("comms", f"{who} and {other} both claim {text}")

    for e in model.enabled_extensions():
        who = f"{e['_kind']} {e['id']}"
        res = e.get("resources", {})
        for flag in e.get("flags", []):
            if any(str(flag).startswith(p) for p in cpu["forbidden_flag_prefixes"]):
                f.error("cpu", f"{who}: flag {flag} changes the CPU, FPU or ABI. Every unit must use "
                        f"{cpu['required_cpu']} {' '.join(cpu['required_flags'])}; mixed ABIs corrupt calls at run time")
            elif str(flag).startswith(("-I", "-include", "-isystem", "-iquote")):
                f.error("cpu", f"{who}: use \"include_dirs\" instead of the flag {flag}")
        for task in res.get("tasks", []):
            name = task.get("name", "?")
            prio, stack = numbers([task.get("priority", 0), task.get("stack_bytes", 0)], "task value", f, who) or (0, 0)
            if not 1 <= prio < rtos["max_priorities"]:
                f.error("cpu", f"{who}: task {name} priority {prio} is outside 1..{rtos['max_priorities'] - 1}")
            if stack < rtos["min_task_stack_bytes"]:
                f.error("cpu", f"{who}: task {name} stack {stack} B is below the {rtos['min_task_stack_bytes']} B minimum")
            heap += stack
        heap += sum(numbers([res.get("heap_bytes", 0)], "heap_bytes", f, who))
        for irq in res.get("irq", []):
            number, prio = numbers([irq.get("number", -1), irq.get("priority", 7)], "irq value", f, who) or (-1, 7)
            owner = cpu["irq"]["stock"].get(str(number))
            if not 0 <= number < cpu["irq"]["count"]:
                f.error("cpu", f"{who}: IRQ {number} does not exist")
            elif owner:
                f.error("cpu", f"{who}: IRQ {number} belongs to {owner}")
            if prio < cpu["irq"]["min_priority_value"]:
                f.warning("cpu", f"{who}: IRQ {number} priority {prio} preempts the stock drivers (they run at "
                          f"{cpu['irq']['min_priority_value']}); FreeRTOS calls from it are unsafe")
            claim("irq", number, who, f"IRQ {number}")
        b = res.get("ble", {})
        for sid in numbers(b.get("pb_services"), "service id", f, who):
            owner = next((v for k, v in ble["pb_services"].items() if num(k) == sid), None)
            if not 0 <= sid <= 0xFF:
                f.error("comms", f"{who}: transport service id 0x{sid:X} does not fit the one-byte header field")
            elif owner and owner not in disabled:
                f.error("comms", f"{who}: transport service id 0x{sid:02X} is the stock {owner} service")
            claim("service", sid, who, f"transport service id 0x{sid:02X}")
        lo, hi = num(ble["wsf_events"]["start"]), num(ble["wsf_events"]["end"])
        for event in numbers(b.get("wsf_events"), "WSF event", f, who):
            if lo <= event <= hi:
                f.error("comms", f"{who}: WSF event 0x{event:02X} is inside the stock range 0x{lo:02X}..0x{hi:02X}")
            claim("wsf", event, who, f"WSF event 0x{event:02X}")
        if "max_payload" in b and num(b["max_payload"]) > ble["transport_max_payload"]:
            f.error("comms", f"{who}: payload {num(b['max_payload'])} B exceeds the {ble['transport_max_payload']} B "
                    "phone transport limit; the reassembly buffer is static")
        if num(b.get("connections", 0)) > 0:
            f.warning("comms", f"{who}: asks for {b['connections']} more BLE connection(s). The host has "
                      f"{ble['max_connections']} connection blocks shared with the phone and ring links")
        apps = stock_ui_apps()
        for app in numbers(res.get("ui_apps"), "UI app id", f, who):
            if app in apps:
                f.error("comms", f"{who}: UI registry id 0x{app:X} is used by a stock page")
            claim("ui", app, who, f"UI registry id 0x{app:X}")
        tf = comms["tinyframe"]
        for kind in numbers(res.get("tinyframe_types"), "TinyFrame type", f, who):
            owner = next((v for k, v in tf["stock_types"].items() if num(k) == kind), None)
            if owner:
                f.error("comms", f"{who}: TinyFrame type 0x{kind:04X} is the stock {owner} record")
            claim("tinyframe", kind, who, f"TinyFrame type 0x{kind:04X}")
        for bus in res.get("buses", []):
            if bus in comms["reserved_buses"]:
                f.error("comms", f"{who}: {bus} is wired to the {comms['reserved_buses'][bus]} and cannot be shared")
            claim("bus", bus, who, f"bus {bus}")
        for dev in res.get("i2c", []):
            bus = comms["i2c"].get(str(dev.get("bus")))
            address = numbers([dev.get("address", -1)], "I2C address", f, who)
            if bus is None:
                f.error("comms", f"{who}: I2C bus {dev.get('bus')} is not routed on the G2 (buses: {', '.join(comms['i2c'])})")
            elif address:
                stock = next((v for k, v in bus["devices"].items() if num(k) == address[0]), None)
                if not 0x08 <= address[0] <= 0x77:
                    f.error("comms", f"{who}: I2C address 0x{address[0]:02X} is reserved")
                elif stock:
                    f.error("comms", f"{who}: I2C bus {dev['bus']} address 0x{address[0]:02X} is the {stock}")
                else:
                    f.info("comms", f"{who}: I2C bus {dev['bus']} ({bus['instance']}, {bus['rate_hz'] // 1000} kHz) "
                           f"is shared with {', '.join(bus['devices'].values())}; take the bus mutex")
                claim("i2c", (str(dev["bus"]), address[0]), who, f"I2C bus {dev['bus']} address 0x{address[0]:02X}")
        for pad in numbers(res.get("gpio"), "GPIO pad", f, who):
            owner = comms["gpio"]["stock"].get(str(pad))
            if not 0 <= pad < 224:
                f.error("comms", f"{who}: GPIO{pad} does not exist")
            elif owner:
                f.error("comms", f"{who}: GPIO{pad} is the stock {owner} pad")
            else:
                f.warning("comms", f"{who}: GPIO{pad} is not in the recovered board table; only "
                          f"{comms['gpio']['pads_bonded']} pads are bonded and its routing is unknown")
            claim("gpio", pad, who, f"GPIO{pad}")
    if heap:
        total = rtos["heap_bytes"]
        text = (f"Community tasks and allocations need {heap:,} B of the {total:,} B FreeRTOS heap "
                f"({100 * heap / total:.1f}%); stock heap use is not measured")
        if heap > total * rtos["community_heap_error_fraction"]:
            f.error("cpu", text)
        elif heap > total * rtos["community_heap_warn_fraction"]:
            f.warning("cpu", text)
        else:
            f.info("cpu", text)


def run(model, elf_path=None):
    findings = Findings()
    check_components(model, findings)
    check_community(model, findings)
    check_memory(model, findings, elf_path)
    check_cpu_and_comms(model, findings)
    return findings


def render(findings, verbose=True):
    lines = []
    for level in ("error", "warning", "info"):
        for row in findings.rows:
            if row["level"] != level:
                continue
            lines.append(f"{level.upper():7} [{row['area']}] {row['message']}")
            if verbose:
                lines += [f"          {d}" for d in row["detail"] if d]
    lines.append(f"{findings.count('error')} errors, {findings.count('warning')} warnings")
    return lines
