#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Configure the G2 main application: components, memory layout, community code.

    opencfw_config.py menuconfig                 interactive editor
    opencfw_config.py show [--all]               current values
    opencfw_config.py set KEY=VALUE ...          change values (`show --all` lists the keys)
    opencfw_config.py enable|disable ID ...      a component, community component or patch
    opencfw_config.py defconfig                  back to the stock configuration
    opencfw_config.py check [--elf IMAGE] [--strict]
    opencfw_config.py deps                       every reference into the disabled components
    opencfw_config.py generate                   write build inputs under build/config/g2/
    opencfw_config.py build [--out DIR]          generate, compile, link, then check the image
    opencfw_config.py community list|new|capture|remove ...

Choices are stored in .config.json (or $OPENCFW_CONFIG). The checks and their
limits are described in docs/menuconfig.md.
"""
import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import generate as gen  # noqa: E402
import verify  # noqa: E402
from model import BUILD_MARKER as MARKER, COMMUNITY, DEVICE, ID_RE, OUT_DIR, ROOT, Model, rel  # noqa: E402


def resolve_id(model, name):
    for prefix in ("component.", "community.component.", "community.patch."):
        if prefix + name in model.symbols():
            return prefix + name
    raise KeyError(f"no component, community component or patch is called {name!r}")


def cmd_show(model, args):
    for key, spec in model.symbols().items():
        value = model.get(key)
        if not args.all and key not in model.values:
            continue
        text = f"0x{value:X}" if spec["type"] == "hex" else json.dumps(value)
        flags = " (essential)" if spec.get("locked") else "" if key in model.values else " (default)"
        print(f"{key} = {text}{flags}")
    if not args.all and not model.values:
        print("stock configuration; `show --all` lists every key")
    return 0


def cmd_set(model, args):
    for item in args.items:
        key, sep, value = item.partition("=")
        if not sep:
            raise ValueError(f"expected KEY=VALUE, got {item!r}")
        print(f"{key} = {json.dumps(model.set(key, value))}")
    model.save()
    return 0


def cmd_toggle(model, args):
    for name in args.ids:
        model.set(resolve_id(model, name), args.command == "enable")
    model.save()
    return 0


def cmd_defconfig(model, args):
    model.reset()
    model.save()
    print(f"{rel(model.config_path)}: stock configuration")
    return 0


def cmd_check(model, args):
    findings = verify.run(model, args.elf)
    print("\n".join(verify.render(findings)))
    return 1 if findings.count("error") or (args.strict and findings.count("warning")) else 0


def cmd_deps(model, args):
    analysis = verify.dependency_analysis(model)
    if analysis is None:
        print("no baseline build; run `make sources SOURCES_OUT=build/<fresh-dir>` first")
        return 1
    for row in analysis["missing"]:
        print(f"{row['component'] or '?'}\t{row['symbol']}\t{row['kind']}\t{row['size']}\t{', '.join(row['users'])}")
    print(f"{len(analysis['missing'])} references into disabled components (baseline {analysis['report']})", file=sys.stderr)
    return 0


def cmd_generate(model, args):
    findings, written = gen.generate(model)
    print("\n".join(verify.render(findings, verbose=written is None)))
    if written is None:
        print("nothing generated: fix the errors above", file=sys.stderr)
        return 1
    for path in written:
        print(f"wrote {path}")
    return 0


def cmd_build(model, args):
    if cmd_generate(model, args):
        return 1
    out = (ROOT / args.out).resolve()
    if not out.is_relative_to(ROOT / "build"):
        raise ValueError("--out must be inside build/")
    if out.exists() and any(out.iterdir()):
        if not (out / MARKER).is_file():
            raise ValueError(f"{rel(out)} holds something else; choose another --out")
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / MARKER).write_text("output of `opencfw_config.py build`; replaced on the next run\n")
    steps = [
        [sys.executable, "tools/build/sources.py", "build", "--device", DEVICE, "--payload", model.payload,
         "--manifest", rel(OUT_DIR / "sources.json"), "--out", str(out / "sources")],
        [sys.executable, "tools/build/link_g2_sources.py", "--source-out", str(out / "sources"),
         "--out", str(out / "link"), "--payload", model.payload,
         "--apollo-main-ld", rel(OUT_DIR / f"{model.payload}.ld")],
    ]
    for argv in steps:
        print("$ " + " ".join(argv), flush=True)
        code = subprocess.run(argv, cwd=ROOT).returncode
        if code:
            print(f"build stopped: {argv[1]} exited {code}", file=sys.stderr)
            return code
    elf = out / "link" / model.payload / f"{model.payload}.elf"
    findings = verify.run(model, elf)
    print("\n".join(verify.render(findings)))
    print(f"image: {rel(elf)} (not validated on hardware)")
    return 1 if findings.count("error") else 0


# --- community tree -------------------------------------------------------------

COMPONENT_TEMPLATE = {
    "schema": 1, "id": "", "title": "", "help": "", "device": DEVICE, "payload": "g2-apollo-main",
    "author": "", "license": "MIT", "default": False,
    "sources": ["main.c"], "include_dirs": [], "flags": [], "depends": [], "conflicts": [], "provides": [],
    "options": [], "init": {"function": "", "priority": 100},
    "resources": {"tasks": [], "heap_bytes": 0, "memory": [], "irq": [], "gpio": [], "i2c": [], "buses": [],
                  "ble": {"pb_services": [], "wsf_events": []}, "ui_apps": [], "tinyframe_types": []},
}
PATCH_TEMPLATE = {
    "schema": 1, "id": "", "title": "", "help": "", "device": DEVICE, "author": "", "license": "MIT",
    "default": False, "patches": [], "depends": [], "conflicts": [], "resources": {},
}


def community_dir(kind, name):
    if not ID_RE.match(name):
        raise ValueError("ids use lower-case letters, digits and '-', starting with a letter")
    return COMMUNITY / ("components" if kind == "component" else "patches") / name


def cmd_community(model, args):
    if args.action == "list":
        for kind, store in (("component", model.community_components), ("patch", model.community_patches)):
            for cid, c in store.items():
                state = "on " if model.get(f"community.{kind}.{cid}") else "off"
                print(f"{state} {kind:9} {cid:24} {c.get('title', '')}")
        for error in model.community_errors:
            print(f"invalid: {error}")
        return 0
    if args.action == "new":
        directory = community_dir(args.kind, args.id)
        if directory.exists() or args.id in model.community_components or args.id in model.community_patches:
            raise ValueError(f"{args.id} already exists")
        directory.mkdir(parents=True)
        if args.kind == "component":
            fn = args.id.replace("-", "_") + "_init"
            data = dict(COMPONENT_TEMPLATE, id=args.id, title=args.id, init={"function": fn, "priority": 100})
            (directory / "component.json").write_text(json.dumps(data, indent=2) + "\n")
            (directory / "main.c").write_text(
                f"/* SPDX-License-Identifier: MIT */\n#include <stdint.h>\n\nvoid {fn}(void);\n\nvoid {fn}(void)\n{{\n}}\n")
        else:
            (directory / "patch.json").write_text(json.dumps(dict(PATCH_TEMPLATE, id=args.id, title=args.id), indent=2) + "\n")
        print(f"created {rel(directory)}; edit its manifest, then `make menuconfig` to enable it")
        return 0
    if args.action == "capture":
        directory = community_dir("patch", args.id)
        manifest_path = directory / "patch.json"
        if not manifest_path.is_file():
            raise ValueError(f"{rel(directory)} does not exist; run `community new patch {args.id}` first")
        paths = args.paths or [f"{DEVICE}/src"]
        diff = subprocess.run(["git", "diff", "--no-color", "--no-ext-diff", "HEAD", "--", *paths],
                              cwd=ROOT, capture_output=True, text=True, check=True).stdout
        if not diff.strip():
            raise ValueError("no uncommitted changes under " + ", ".join(paths))
        data = json.loads(manifest_path.read_text())
        name = f"{len(data.get('patches', [])) + 1:04d}-{args.id}.patch"
        (directory / name).write_text(diff)
        data.setdefault("patches", []).append(name)
        manifest_path.write_text(json.dumps(data, indent=2) + "\n")
        print(f"wrote {rel(directory / name)} ({diff.count(chr(10))} lines) from the uncommitted changes in "
              f"{', '.join(paths)}. The working tree was left as it is; restore those files yourself "
              "once the patch checks out.")
        return 0
    if args.action == "remove":
        key = resolve_id(model, args.id)
        if not key.startswith("community."):
            raise ValueError(f"{args.id} is a core component; disable it instead")
        store = model.community_components if ".component." in key else model.community_patches
        directory = store[args.id]["_dir"]
        if not args.yes:
            print(f"would delete {rel(directory)}; pass --yes to confirm")
            return 1
        shutil.rmtree(directory)
        for stale in [k for k in model.values if k == key or k.startswith(f"option.{args.id}.")]:
            del model.values[stale]
        model._symbols = None
        model.community_components.pop(args.id, None)
        model.community_patches.pop(args.id, None)
        model.save()
        print(f"deleted {rel(directory)}")
        return 0
    return 1


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", type=Path, help="configuration file (default .config.json)")
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("menuconfig")
    sub.add_parser("show").add_argument("--all", action="store_true")
    sub.add_parser("set").add_argument("items", nargs="+", metavar="KEY=VALUE")
    for name in ("enable", "disable"):
        sub.add_parser(name).add_argument("ids", nargs="+")
    sub.add_parser("defconfig")
    check = sub.add_parser("check")
    check.add_argument("--elf", type=Path, help="a linked image to measure exactly")
    check.add_argument("--strict", action="store_true", help="warnings also fail")
    sub.add_parser("deps")
    sub.add_parser("generate")
    sub.add_parser("build").add_argument("--out", default="build/config-build")
    community = sub.add_parser("community").add_subparsers(dest="action", required=True)
    community.add_parser("list")
    new = community.add_parser("new")
    new.add_argument("kind", choices=("component", "patch"))
    new.add_argument("id")
    capture = community.add_parser("capture")
    capture.add_argument("id")
    capture.add_argument("paths", nargs="*")
    remove = community.add_parser("remove")
    remove.add_argument("id")
    remove.add_argument("--yes", action="store_true")
    args = parser.parse_args()
    try:
        model = Model(args.config)
        if args.command == "menuconfig":
            if not (sys.stdin.isatty() and sys.stdout.isatty()):
                print("menuconfig needs a terminal; use `show`, `set`, `enable` and `disable` instead", file=sys.stderr)
                return 2
            import tui
            tui.run(model)
            return 0
        handler = {"show": cmd_show, "set": cmd_set, "enable": cmd_toggle, "disable": cmd_toggle,
                   "defconfig": cmd_defconfig, "check": cmd_check, "deps": cmd_deps,
                   "generate": cmd_generate, "build": cmd_build, "community": cmd_community}[args.command]
        return handler(model, args)
    except (ValueError, KeyError, RuntimeError) as error:
        print(f"error: {error.args[0] if error.args else error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
