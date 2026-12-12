#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build a bounded 2.2.6.10 hybrid candidate with the C watchdog start.

The locked stock image remains the baseline. This deliberately nonidentical
source replacement is a simulator candidate, not a source-complete release.
"""
from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

from source_providers import functions, link_function

ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path("g2/src/apollo-main/drivers/x-03-watchdog/watchdog_start.c")
PAYLOAD = "ota_s200_firmware_ota.bin"
STOCK_PAYLOAD_SHA256 = "36c5b0e499a68ac2493a497bdab9740fd3e7027730c26a9094eca47268a27863"
STOCK_BUNDLE_SHA256 = "f4dfb0b49ad3de3c2daf17f8a27a157c3dc98411d6a0d3ab2cfd0918f41b9afa"
ADDRESS = 0x4B29D8
LOAD_ADDRESS = 0x438000
WRAPPER_SIZE = 32
PROVIDER_SIZE = 32
BINDINGS = {
    "am_hal_wdt_stop_52a38a": 0x52A38A,
    "am_hal_wdt_config_52a2d8": 0x52A2D8,
    "am_hal_wdt_start_52a32c": 0x52A32C,
    "g2_wdt_config_20000950": 0x20000950,
}


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_packager():
    path = ROOT / "g2/tools/open_cfw.py"
    spec = importlib.util.spec_from_file_location("g2_watchdog_packager", path)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def build(baseline: Path, output: Path) -> None:
    baseline = baseline.resolve()
    output = output.resolve()
    if output.exists():
        raise ValueError(f"output already exists: {output}")
    report = json.loads((baseline / "build-report.json").read_text())
    if report.get("compiler_mode", {}).get("mode") != "license-free" or report.get("source_completeness_proven") is not False:
        raise ValueError("baseline must be a license-free hybrid build")
    stock_bundle = (baseline / "g2-openCFW-s200_v2.2.6.10.evenota.bin").read_bytes()
    if digest(stock_bundle) != STOCK_BUNDLE_SHA256:
        raise ValueError("baseline bundle differs from locked stock")
    stock = (baseline / "payloads" / PAYLOAD).read_bytes()
    if digest(stock) != STOCK_PAYLOAD_SHA256:
        raise ValueError("baseline main payload differs from locked stock")
    offset = WRAPPER_SIZE + ADDRESS - LOAD_ADDRESS
    if not WRAPPER_SIZE <= offset < len(stock) - PROVIDER_SIZE:
        raise ValueError("provider address falls outside application")
    main_accounting = next(entry for entry in report["payloads"]
                           if entry["payload"] == "g2-apollo-main")
    owner = next((region for region in main_accounting["regions"]
                  if region["start"] <= offset and offset + PROVIDER_SIZE <= region["end"]), None)
    if owner is None or owner["owner"] != "binary-pull-through":
        raise ValueError("watchdog region is not fully stock-backed in baseline")

    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".g2-watchdog-overlay-", dir=output.parent) as temporary:
        stage = Path(temporary)
        qualification = stage / "qualification"
        command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                   "--out", str(qualification), "--source", str(SOURCE),
                   "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                   "--link-functions", "--match-functions"]
        with (stage / "compile.log").open("w") as log:
            subprocess.run(command, cwd=ROOT, check=True, stdout=log, stderr=subprocess.STDOUT)
        qualification_report = json.loads((qualification / "qualification.json").read_text())
        if qualification_report.get("candidate_units") != 1 or qualification_report.get("compiled_units") != 1:
            raise ValueError("watchdog source did not compile as one unit")
        obj = qualification / "compilation/0000/unit.o"
        matches = [item for item in functions(obj) if item["symbol"] == "watchdog_start_4b29d8"]
        if len(matches) != 1 or matches[0]["size"] != PROVIDER_SIZE:
            raise ValueError("watchdog provider is not one bounded 32-byte function")
        if {item["symbol"] for item in matches[0]["relocation_records"]} != set(BINDINGS):
            raise ValueError("watchdog relocation set changed")
        provider, link_command = link_function(obj, matches[0], ADDRESS, BINDINGS, stage / "linked")
        if len(provider) != PROVIDER_SIZE or provider == stock[offset:offset + PROVIDER_SIZE]:
            raise ValueError("watchdog source candidate has an unexpected body")

        image = bytearray(stock)
        image[offset:offset + PROVIDER_SIZE] = provider
        struct.pack_into("<I", image, 4, zlib.crc32(image[8:]) & 0xFFFFFFFF)
        if zlib.crc32(image[8:]) & 0xFFFFFFFF != struct.unpack_from("<I", image, 4)[0]:
            raise ValueError("application wrapper CRC mismatch")

        manifest = json.loads((ROOT / "g2/manifests/g2-2.2.6.10.json").read_text())
        payloads = {
            component["name"]: (bytes(image) if component["name"] == "apollo_main" else
                                (baseline / "payloads" / Path(component["provider"]["path"]).name).read_bytes())
            for component in manifest["components"]
        }
        packager = load_packager()
        bundle, _ = packager.assemble_evenota(manifest, payloads)
        packager.validate_evenota_image(bundle, manifest)
        (stage / PAYLOAD).write_bytes(image)
        (stage / "mainapp.bin").write_bytes(image[WRAPPER_SIZE:])
        (stage / "g2-watchdog-source-candidate.evenota.bin").write_bytes(bundle)
        (stage / "provider.bin").write_bytes(provider)
        changed = [index for index, (left, right) in enumerate(zip(stock, image)) if left != right]
        if any(index not in range(offset, offset + PROVIDER_SIZE) and index not in range(4, 8)
               for index in changed):
            raise ValueError("unexpected mutation outside watchdog and wrapper CRC")
        receipt = {
            "schema": 1,
            "status": "simulator_candidate",
            "source_completeness_proven": False,
            "source": str(SOURCE),
            "source_sha256": digest((ROOT / SOURCE).read_bytes()),
            "qualification": {"candidate_units": 1, "compiled_units": 1,
                              "selected_exact_regions": qualification_report.get("selected_regions", 0)},
            "link_command": link_command,
            "stock_region": {"address": hex(ADDRESS), "size": PROVIDER_SIZE,
                             "sha256": digest(stock[offset:offset + PROVIDER_SIZE])},
            "source_region": {"address": hex(ADDRESS), "size": PROVIDER_SIZE,
                              "sha256": digest(provider)},
            "payload_sha256": digest(image),
            "bundle_sha256": digest(bundle),
            "changed_payload_offsets": [hex(index) for index in changed],
            "apollo_main_binary_pull_through_bytes": main_accounting["totals"]["binary-pull-through"] - PROVIDER_SIZE,
            "apollo_main_source_built_bytes": main_accounting["totals"]["source-built"] + PROVIDER_SIZE,
            "limits": ["Only the watchdog start function is replaced by this provider.",
                       "The remaining payload bytes retain stock or other baseline ownership.",
                       "Simulator execution and hardware behavior require separate verification."],
        }
        (stage / "overlay-report.json").write_text(json.dumps(receipt, indent=2) + "\n")
        stage.rename(output)
    print(json.dumps({"output": str(output), "payload_sha256": receipt["payload_sha256"],
                      "bundle_sha256": receipt["bundle_sha256"]}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    build(args.baseline, args.out)
