# SPDX-License-Identifier: MIT
"""Tests for the configuration model, checks and generator.

They run against the tracked catalog, hardware file and source manifest, with
a temporary configuration file and a synthetic community tree. No compiler,
baseline build or payload is needed.
"""
import difflib
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import generate  # noqa: E402
import model as model_module  # noqa: E402
import verify  # noqa: E402
from elfinfo import Elf, region_usage  # noqa: E402
from model import ROOT, Model  # noqa: E402


def messages(findings, level):
    return [r["message"] for r in findings.rows if r["level"] == level]


class Fixture(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dir = Path(self.tmp.name)
        self.saved_community = model_module.COMMUNITY
        model_module.COMMUNITY = self.dir / "community"
        self.addCleanup(lambda: setattr(model_module, "COMMUNITY", self.saved_community))

    def model(self, baseline=None):
        m = Model(self.dir / "config.json")
        m._baseline = baseline if baseline is not None else False
        m.baseline_elf_path = lambda: None
        return m

    def component(self, cid, **fields):
        d = model_module.COMMUNITY / "components" / cid
        d.mkdir(parents=True)
        (d / "main.c").write_text("void f(void);\nvoid f(void) {}\n")
        data = {"schema": 1, "id": cid, "title": cid, "license": "MIT", "sources": ["main.c"]}
        data.update(fields)
        (d / "component.json").write_text(json.dumps(data))

    def patch(self, cid, text, **fields):
        d = model_module.COMMUNITY / "patches" / cid
        d.mkdir(parents=True)
        (d / "0001.patch").write_text(text)
        data = {"schema": 1, "id": cid, "title": cid, "license": "MIT", "patches": ["0001.patch"]}
        data.update(fields)
        (d / "patch.json").write_text(json.dumps(data))

    def enabled(self, cid, kind="component", **fields):
        (self.component if kind == "component" else self.patch)(cid, **fields)
        m = self.model()
        m.set(f"community.{kind}.{cid}", True)
        return m


class CatalogTest(Fixture):
    def test_every_unit_has_one_owner_and_essentials_exist(self):
        m = self.model()
        owners = {u["component"] for u in m.units()}
        self.assertLessEqual(owners, set(m.components))
        for cid in ("core-update", "core-watchdog", "core-ble", "core-platform", "translate", "terminal"):
            self.assertIn(cid, owners, f"{cid} matches no unit; update config/g2/components.json")

    def test_recovery_path_units_are_essential(self):
        m = self.model()
        for unit in m.units():
            if "/a-01-ota-service/" in unit["source"] or "/self-recovery/" in unit["source"]:
                self.assertEqual(unit["component"], "core-update", unit["source"])

    def test_stock_configuration_has_no_errors(self):
        findings = verify.run(self.model())
        self.assertEqual(messages(findings, "error"), [])

    def test_essential_component_cannot_be_disabled(self):
        m = self.model()
        with self.assertRaises(ValueError):
            m.set("component.core-update", False)
        m.values["component.core-update"] = False  # hand-edited file
        self.assertTrue(m.get("component.core-update"))
        self.assertTrue(any("essential" in x for x in messages(verify.run(m), "error")))

    def test_values_round_trip_and_defaults_are_not_stored(self):
        m = self.model()
        m.set("component.translate", "n")
        m.set("reserve.MRAM", "0x4000")
        m.set("reserve.MRAM", 0)
        m.save()
        self.assertEqual(json.loads(m.config_path.read_text())["values"], {"component.translate": False})
        self.assertFalse(self.model().get("component.translate"))
        with self.assertRaises(KeyError):
            m.set("component.nope", True)
        with self.assertRaises(ValueError):
            m.set("reserve.MRAM", "0x7FFFFFFF")


class DependencyTest(Fixture):
    def baseline(self, m):
        """Synthetic symbol tables: one translate unit, one core unit that calls into it."""
        sources = {c: next(u["source"] for u in m.units() if u["component"] == c)
                   for c in ("translate", "core-other")}
        return {"report": "synthetic", "units": {
            sources["translate"]: {"link": True, "flash": 1000, "data": 8, "bss": 16,
                                   "defined": {"tr_entry": ["func", 20], "tr_state": ["object", 12]}, "undefined": []},
            sources["core-other"]: {"link": True, "flash": 10, "data": 0, "bss": 0,
                                    "defined": {"core_fn": ["func", 4]},
                                    "undefined": ["tr_entry", "tr_state", "tr_alias", "__bss_start"]},
        }}

    def test_reference_into_disabled_component(self):
        m = self.model()
        m._baseline = self.baseline(m)
        m.manifest["payloads"][m.payload]["compose"]["defsym"] = {"tr_alias": "tr_entry"}
        self.assertEqual(verify.dependency_analysis(m)["missing"], [])
        m.set("component.translate", False)
        analysis = verify.dependency_analysis(m)
        self.assertEqual([r["symbol"] for r in analysis["missing"]], ["tr_alias", "tr_entry", "tr_state"])
        self.assertEqual(analysis["dead_aliases"], ["tr_alias"])
        self.assertEqual(analysis["freed"]["flash"], 1000)
        self.assertTrue(any("still references 3" in x for x in messages(verify.run(m), "error")))
        m.set("stub.translate", "auto")
        findings = verify.run(m)
        self.assertEqual(messages(findings, "error"), [])
        self.assertTrue(any("stubs" in x for x in messages(findings, "warning")))

    def test_community_component_can_provide_replacements(self):
        self.component("tr-lite", provides=["tr_entry", "tr_state", "tr_alias"])
        m = self.model()
        m._baseline = self.baseline(m)
        m.set("component.translate", False)
        m.set("community.component.tr-lite", True)
        self.assertEqual(verify.dependency_analysis(m)["missing"], [])

    def test_disabling_without_a_baseline_is_an_error(self):
        m = self.model()
        m.set("component.translate", False)
        self.assertTrue(any("no baseline" in x for x in messages(verify.run(m), "error")))

    def test_generated_manifest_and_stubs(self):
        m = self.model()
        m._baseline = self.baseline(m)
        m.manifest["payloads"][m.payload]["compose"]["defsym"] = {"tr_alias": "tr_entry"}
        m.set("component.translate", False)
        m.set("stub.translate", "auto")
        out = self.dir / "out"
        findings, written = generate.generate(m, out)
        self.assertIsNotNone(written, messages(findings, "error"))
        manifest = json.loads((out / "sources.json").read_text())
        owner = m.owner_of()
        for unit in manifest["units"]:
            if owner.get(unit["source"]) == "translate":
                self.assertIs(unit["build"], False)
        self.assertNotIn("tr_alias", manifest["payloads"][m.payload]["compose"]["defsym"])
        stubs = (out / "opencfw_disabled_stubs.c").read_text()
        self.assertIn("uint64_t tr_entry(void) { return 0; }", stubs)
        self.assertIn("uint8_t tr_state[12];", stubs)
        self.assertIn("#define OPENCFW_CONFIG_TRANSLATE 0", (out / "opencfw_config.h").read_text())
        self.assertEqual(m.manifest["units"], json.loads(m.manifest_path.read_text())["units"],
                         "the tracked manifest must not be modified")


class MemoryTest(Fixture):
    def test_reservations_stack_down_from_the_top(self):
        self.component("store", resources={"memory": [{"name": "store", "region": "MRAM", "size": 100}]})
        m = self.model()
        m.set("reserve.MRAM", "0x3000")
        m.set("community.component.store", True)
        rows, problems = m.reservations()
        self.assertEqual(problems, [])
        self.assertEqual([(r["name"], r["start"], r["size"]) for r in rows],
                         [("user_mram", 0x7FA000, 0x4000), ("store", 0x7F8000, 0x2000)])
        self.assertEqual(m.region_table()["MRAM"][1], 0x3C6000 - 0x6000)

    def test_reservation_larger_than_free_space_is_an_error(self):
        m = self.model()
        m.set("reserve.MRAM", "0x100000")  # 1 MiB; the stock image leaves about 0.4 MiB
        self.assertTrue(any(x.startswith("MRAM:") for x in messages(verify.run(m), "error")))

    def test_nor_reservation_rules(self):
        m = self.model()
        m.set("reserve.NOR.offset", "0x01500000")
        m.set("reserve.NOR.size", "0x10000")
        self.assertTrue(any("littlefs" in x for x in messages(verify.run(m), "error")))
        m.set("reserve.NOR.offset", "0x00100000")
        findings = verify.run(m)
        self.assertEqual(messages(findings, "error"), [])
        self.assertTrue(any("not known" in x for x in messages(findings, "warning")))
        m.set("reserve.NOR.size", "0x10800")
        self.assertTrue(any("sector" in x for x in messages(verify.run(m), "error")))

    def test_linker_script_gets_regions_and_guards(self):
        m = self.model()
        self.assertTrue(generate.linker_text(m, []).endswith((ROOT / m.hardware["linker_script"]).read_text()))
        m.set("reserve.SSRAM", "0x2000")
        rows, _ = m.reservations()
        text = generate.linker_text(m, rows)
        self.assertIn(".opencfw_region.user_ssram 0x2037E000 (NOLOAD) :", text)
        self.assertIn("ASSERT(ADDR(.noinit) + SIZEOF(.noinit) <= 0x2037E000", text)
        self.assertLess(text.index(".opencfw_region.user_ssram"), text.index("/DISCARD/"))

    def test_region_usage_and_vector_check_on_a_linked_image(self):
        path = self.dir / "image.elf"
        path.write_bytes(fake_elf([
            (".text", 1, 6, 0x438000, struct.pack("<II", 0x2007FB00, 0x438101) + b"\0" * 0x1F8),
            (".data", 1, 3, 0x20000000, b"\1" * 0x40),
            (".bss", 8, 3, 0x20080000, 0x1000),
        ], load=[(0x438000, 0x438000, ".text"), (0x20000000, 0x438200, ".data")]))
        m = self.model()
        usage = region_usage(Elf(path), m.region_table())
        self.assertEqual((usage["MRAM"], usage["DTCM"], usage["SSRAM"]), (0x240, 0x40, 0x1000))
        findings = verify.run(m, path)
        self.assertEqual(messages(findings, "error"), [])
        self.assertTrue(any("SP 0x2007FB00" in x for x in messages(findings, "info")))
        bad = self.dir / "bad.elf"
        bad.write_bytes(fake_elf([(".text", 1, 6, 0x438000, struct.pack("<II", 0x20090000, 0x438100) + b"\0" * 8)],
                                 load=[(0x438000, 0x438000, ".text")]))
        errors = messages(verify.run(m, bad), "error")
        self.assertTrue(any("stack pointer" in x for x in errors))
        self.assertTrue(any("Reset vector" in x for x in errors))


class CommunityTest(Fixture):
    def test_invalid_manifest_is_reported_and_not_loaded(self):
        d = model_module.COMMUNITY / "components" / "broken"
        d.mkdir(parents=True)
        (d / "component.json").write_text("{")
        m = self.model()
        self.assertNotIn("broken", m.community_components)
        self.assertTrue(any("invalid JSON" in x for x in messages(verify.run(m), "warning")))

    def test_abi_flags_and_escaping_paths_are_rejected(self):
        m = self.enabled("bad", flags=["-mfloat-abi=soft", "-O3"], sources=["../../x.c"])
        errors = messages(verify.run(m), "error")
        self.assertTrue(any("-mfloat-abi=soft" in x for x in errors))
        self.assertFalse(any("-O3" in x for x in errors))
        self.assertTrue(any("inside its directory" in x for x in errors))

    def test_stock_resources_cannot_be_claimed(self):
        m = self.enabled("grabby", resources={
            "ble": {"pb_services": ["0x05", "0x92"], "wsf_events": ["0xA8"], "max_payload": 8192},
            "ui_apps": ["0x104"], "gpio": [34], "i2c": [{"bus": 7, "address": "0x6B"}, {"bus": 4, "address": "0x20"}],
            "buses": ["IOM6", "IOM1"], "irq": [{"number": 21, "priority": 5}], "tinyframe_types": ["0x0103"],
            "tasks": [{"name": "t", "stack_bytes": 512, "priority": 60}]})
        errors = "\n".join(messages(verify.run(m), "error"))
        for expected in ("0x05 is the stock translate", "WSF event 0xA8", "8192 B exceeds", "UI registry id 0x104",
                         "GPIO34 is the stock I2C4 SCL", "address 0x6B is the nPM1300", "IOM6 is wired",
                         "IRQ 21 belongs to MSPI1", "TinyFrame type 0x0103", "priority 60", "stack 512"):
            self.assertIn(expected, errors)
        for allowed in ("0x92", "IOM1 ", "address 0x20 is"):
            self.assertNotIn(allowed, errors)

    def test_stock_service_id_is_free_once_its_component_is_disabled(self):
        self.component("tr-lite", resources={"ble": {"pb_services": ["0x05"]}})
        m = self.model(baseline={"report": "synthetic", "units": {}})
        m.set("community.component.tr-lite", True)
        self.assertTrue(any("0x05" in x for x in messages(verify.run(m), "error")))
        m.set("component.translate", False)
        self.assertFalse(any("0x05" in x for x in messages(verify.run(m), "error")))

    def test_two_extensions_cannot_claim_the_same_resource(self):
        self.component("one", resources={"ble": {"pb_services": ["0x92"]}})
        self.component("two", resources={"ble": {"pb_services": ["0x92"]}})
        m = self.model()
        m.set("community.component.one", True)
        m.set("community.component.two", True)
        self.assertTrue(any("both claim" in x for x in messages(verify.run(m), "error")))

    def test_heap_budget(self):
        m = self.enabled("hungry", resources={"tasks": [{"name": "t", "stack_bytes": 40000, "priority": 5}],
                                              "heap_bytes": 20000})
        self.assertTrue(any("FreeRTOS heap" in x for x in messages(verify.run(m), "error")))

    def test_dependencies_and_conflicts(self):
        self.component("first", depends=["second"], conflicts=["terminal"])
        self.component("second")
        m = self.model()
        m.set("community.component.first", True)
        errors = "\n".join(messages(verify.run(m), "error"))
        self.assertIn("needs community second", errors)
        self.assertIn("conflicts with terminal", errors)

    def target(self):
        return "g2/src/apollo-main/system/x-03-init/init_table_run.c"

    def test_patch_is_applied_to_a_copy(self):
        original = (ROOT / self.target()).read_text()
        line = "void auto_init_table_run_5bf0bc(void);\n"
        self.assertEqual(original.count(line), 1)
        changed = original.replace(line, line + "void added_by_patch(void);\n")
        diff = "".join(difflib.unified_diff(original.splitlines(True), changed.splitlines(True),
                                            "a/" + self.target(), "b/" + self.target()))
        m = self.enabled("tweak", kind="patch", text=diff)
        self.assertEqual(messages(verify.run(m), "error"), [])
        out = self.dir / "out"
        findings, written = generate.generate(m, out)
        self.assertIsNotNone(written, messages(findings, "error"))
        self.assertIn("added_by_patch", (out / "patched" / self.target()).read_text())
        self.assertEqual((ROOT / self.target()).read_text(), original)
        unit = next(u for u in json.loads((out / "sources.json").read_text())["units"]
                    if u["source"].endswith("patched/" + self.target()))
        self.assertIn("{root}/" + self.target().rsplit("/", 1)[0], unit["flags"])

    def test_stale_or_out_of_scope_patches_are_errors(self):
        stale = f"--- a/{self.target()}\n+++ b/{self.target()}\n@@ -1,2 +1,2 @@\n-no such line\n+x\n context that is absent\n"
        m = self.enabled("stale", kind="patch", text=stale)
        self.assertTrue(any("does not apply" in x for x in messages(verify.run(m), "error")))
        header = "--- a/g2/src/apollo-main/include/g2_fw_version.h\n+++ b/g2/src/apollo-main/include/g2_fw_version.h\n@@ -1 +1 @@\n-a\n+b\n"
        self.patch("hdr", header)
        m = self.model()
        m.set("community.patch.hdr", True)
        self.assertTrue(any("not a g2-apollo-main unit" in x for x in messages(verify.run(m), "error")))
        new_file = "--- /dev/null\n+++ b/g2/src/apollo-main/new.c\n@@ -0,0 +1 @@\n+int x;\n"
        self.patch("adds", new_file)
        m = self.model()
        m.set("community.patch.adds", True)
        self.assertTrue(any("adds or deletes a file" in x for x in messages(verify.run(m), "error")))

    def test_community_units_options_and_init_hooks_are_generated(self):
        self.component("widget", options=[{"key": "RATE", "type": "int", "default": 5},
                                          {"key": "NAME", "type": "string", "default": "w"}],
                       init={"function": "widget_init", "priority": 10}, flags=["-DX={1}"])
        m = self.model()
        m.set("community.component.widget", True)
        m.set("option.widget.RATE", "9")
        out = self.dir / "out"
        findings, written = generate.generate(m, out)
        self.assertIsNotNone(written, messages(findings, "error"))
        header = (out / "opencfw_config.h").read_text()
        self.assertIn("#define OPENCFW_CONFIG_WIDGET_RATE 9", header)
        self.assertIn('#define OPENCFW_CONFIG_WIDGET_NAME "w"', header)
        self.assertIn("widget_init();", (out / "opencfw_community_init.c").read_text())
        manifest = json.loads((out / "sources.json").read_text())
        unit = next(u for u in manifest["units"] if u["source"].endswith("widget/main.c"))
        self.assertEqual(unit["profile"], generate.COMMUNITY_PROFILE)
        self.assertIn("-DX={{1}}", unit["flags"])
        self.assertIn("-include", manifest["profiles"]["g2-apollo-main-1"])


def fake_elf(sections, load):
    """A minimal ELF32 with the given (name, type, flags, addr, bytes-or-size) sections."""
    names = b"\0" + b"".join(s[0].encode() + b"\0" for s in sections) + b".shstrtab\0"
    offsets, blob, at = {}, b"", 52 + 32 * len(load)
    for name, kind, _flags, _addr, body in sections:
        offsets[name] = at + len(blob)
        if kind != 8:
            blob += body
    shstr_off = at + len(blob)
    shoff = shstr_off + len(names)
    header = struct.pack("<4sBBBB8xHHIIIIIHHHHHH", b"\x7fELF", 1, 1, 1, 0, 2, 40, 1, 0, 52, shoff, 0,
                         52, 32, len(load), 40, len(sections) + 2, len(sections) + 1)
    sizes = {s[0]: (s[4] if s[1] == 8 else len(s[4])) for s in sections}
    ph = b"".join(struct.pack("<8I", 1, offsets[name], vaddr, paddr, sizes[name], sizes[name], 5, 4)
                  for vaddr, paddr, name in load)
    sh = struct.pack("<10I", *([0] * 10))
    index = 1
    for name, kind, flags, addr, _body in sections:
        sh += struct.pack("<10I", index, kind, flags, addr, offsets[name], sizes[name], 0, 0, 4, 0)
        index += len(name) + 1
    sh += struct.pack("<10I", index, 3, 0, 0, shstr_off, len(names), 0, 0, 1, 0)
    return header + ph + blob + names + sh


if __name__ == "__main__":
    unittest.main()
