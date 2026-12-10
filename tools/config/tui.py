# SPDX-License-Identifier: MIT
"""Curses front end for `make menuconfig`."""
import curses
import textwrap

import verify

MENUS = [
    ("Applications and pages", ("components", "apps")),
    ("Connectivity", ("components", "connectivity")),
    ("Factory and developer tools", ("components", "developer")),
    ("Core system (essential, read-only)", ("components", "core")),
    ("Community components", ("community", "components")),
    ("Community patches", ("community", "patches")),
    ("Flash and RAM layout", ("memory",)),
    ("Analysis inputs", ("analysis",)),
]
KEYS = "Up/Down move   Enter open/edit   Space toggle   Left/q back   c check   s save   ? help"


class Ui:
    def __init__(self, screen, model):
        self.screen, self.model = screen, model
        self.dirty = False
        self.findings = None
        self.sizes = None
        curses.curs_set(0)
        curses.use_default_colors()
        self.colors = curses.has_colors()
        if self.colors:
            curses.init_pair(1, curses.COLOR_RED, -1)
            curses.init_pair(2, curses.COLOR_YELLOW, -1)
            curses.init_pair(3, curses.COLOR_CYAN, -1)

    def attr(self, pair, fallback=0):
        return curses.color_pair(pair) if self.colors else fallback

    # --- data ----------------------------------------------------------------

    def check(self):
        if self.findings is None:
            self.findings = verify.run(self.model)
            analysis = verify.dependency_analysis(self.model)
            self.sizes = analysis["per_component"] if analysis else {}
        return self.findings

    def changed(self):
        self.dirty = True
        self.findings = None

    def rows(self, menu):
        out = []
        for key, spec in self.model.symbols().items():
            if spec["menu"] == menu and self.model.visible(key):
                out.append(key)
        return out

    def label(self, key):
        spec, value = self.model.symbols()[key], self.model.get(key)
        if spec["type"] == "bool":
            mark = "-*-" if spec.get("locked") else ("[*]" if value else "[ ]")
        elif spec["type"] == "hex":
            mark = f"(0x{value:X})"
        else:
            mark = f"({value})"
        text = f"{mark} {spec['title']}"
        if key.startswith("component.") and self.sizes:
            size = self.sizes.get(key.split(".", 1)[1])
            if size:
                text = f"{text:<58} {size['units']:>4} units {(size['flash'] + size['data']) / 1024:>8,.0f} KiB"
        return text

    # --- drawing -------------------------------------------------------------

    def put(self, y, x, text, attr=0):
        height, width = self.screen.getmaxyx()
        if 0 <= y < height and x < width:
            try:
                self.screen.addnstr(y, x, text, width - x - 1, attr)
            except curses.error:
                pass

    def frame(self, title, lines, selected, top, help_text):
        self.screen.erase()
        height, width = self.screen.getmaxyx()
        self.put(0, 0, f" openCFW G2 configuration - {title}".ljust(width - 1), curses.A_REVERSE)
        body = max(1, height - 8)
        for i, (text, attr) in enumerate(lines[top:top + body]):
            index = top + i
            self.put(2 + i, 2, text, attr | (curses.A_REVERSE if index == selected else 0))
        y = height - 5
        for line in textwrap.wrap(help_text or "", max(20, width - 4))[:3]:
            self.put(y, 2, line, curses.A_DIM)
            y += 1
        f = self.check()
        errors, warnings = f.count("error"), f.count("warning")
        status = f" {errors} errors, {warnings} warnings{'   [modified]' if self.dirty else ''}"
        self.put(height - 2, 0, status.ljust(width - 1),
                 self.attr(1, curses.A_BOLD) if errors else self.attr(2) if warnings else 0)
        self.put(height - 1, 0, f" {KEYS}"[:width - 1], curses.A_REVERSE)
        self.screen.refresh()
        return body

    def prompt(self, text):
        height, width = self.screen.getmaxyx()
        self.put(height - 2, 0, " " * (width - 1))
        self.put(height - 2, 0, f" {text}: ")
        curses.echo()
        curses.curs_set(1)
        try:
            raw = self.screen.getstr(height - 2, len(text) + 3, 120)
        finally:
            curses.noecho()
            curses.curs_set(0)
        return raw.decode(errors="replace").strip()

    def message(self, text):
        height, width = self.screen.getmaxyx()
        self.put(height - 2, 0, f" {text} (press a key)".ljust(width - 1), self.attr(2, curses.A_BOLD))
        self.screen.getch()

    # --- screens -------------------------------------------------------------

    def pager(self, title, lines):
        top = 0
        while True:
            self.screen.erase()
            height, width = self.screen.getmaxyx()
            self.put(0, 0, f" {title}".ljust(width - 1), curses.A_REVERSE)
            for i, line in enumerate(lines[top:top + height - 2]):
                attr = self.attr(1) if line.startswith("ERROR") else self.attr(2) if line.startswith("WARNING") else 0
                self.put(1 + i, 1, line, attr)
            self.put(height - 1, 0, " Up/Down/PgUp/PgDn scroll   q back".ljust(width - 1), curses.A_REVERSE)
            self.screen.refresh()
            key = self.screen.getch()
            page = max(1, height - 3)
            if key in (ord("q"), 27, curses.KEY_LEFT, 10, 13):
                return
            if key in (curses.KEY_DOWN, ord("j")):
                top += 1
            elif key in (curses.KEY_UP, ord("k")):
                top -= 1
            elif key in (curses.KEY_NPAGE, ord(" ")):
                top += page
            elif key == curses.KEY_PPAGE:
                top -= page
            top = max(0, min(top, max(0, len(lines) - page)))

    def show_check(self):
        width = self.screen.getmaxyx()[1]
        lines = []
        for line in verify.render(self.check()):
            lines += textwrap.wrap(line, max(20, width - 3), subsequent_indent="          ") or [""]
        self.pager("Configuration check", lines)

    def help_for(self, key):
        spec = self.model.symbols()[key]
        parts = [spec.get("help", "")]
        if spec.get("locked"):
            parts.append("Essential: " + spec.get("locked_reason", ""))
        if spec.get("risk_note"):
            parts.append("Risk: " + spec["risk_note"])
        if spec.get("source"):
            parts.append("From " + spec["source"])
        return " ".join(p for p in parts if p)

    def edit(self, key):
        spec = self.model.symbols()[key]
        try:
            if spec.get("locked"):
                self.message("Essential: " + spec.get("locked_reason", "cannot be disabled"))
                return
            if spec["type"] == "bool":
                self.model.set(key, not self.model.get(key))
            elif spec["type"] == "choice":
                choices = spec["choices"]
                self.model.set(key, choices[(choices.index(self.model.get(key)) + 1) % len(choices)])
            else:
                raw = self.prompt(f"{spec['title'].strip()} [{key}]")
                if raw == "" and spec["type"] != "string":
                    return
                self.model.set(key, raw)
            self.changed()
        except (ValueError, KeyError) as error:
            self.message(str(error))

    def submenu(self, title, menu):
        selected = top = 0
        while True:
            keys = self.rows(menu)
            if not keys:
                self.message("Nothing here yet; see community/README.md" if menu[0] == "community" else "Nothing to configure")
                return
            selected = min(selected, len(keys) - 1)
            lines = []
            for key in keys:
                spec = self.model.symbols()[key]
                lines.append((self.label(key), curses.A_DIM if spec.get("locked") else 0))
            body = self.frame(title, lines, selected, top, self.help_for(keys[selected]))
            key = self.screen.getch()
            if key in (ord("q"), 27, curses.KEY_LEFT):
                return
            if key in (curses.KEY_DOWN, ord("j")):
                selected = min(selected + 1, len(keys) - 1)
            elif key in (curses.KEY_UP, ord("k")):
                selected = max(selected - 1, 0)
            elif key in (ord(" "), 10, 13, curses.KEY_RIGHT, ord("y"), ord("n")):
                self.edit(keys[selected])
            elif key == ord("c"):
                self.show_check()
            elif key == ord("s"):
                self.save()
            elif key == ord("?"):
                self.pager(keys[selected], textwrap.wrap(self.help_for(keys[selected]) or "No help.", 76))
            top = min(max(top, selected - body + 1), selected)

    def save(self):
        self.model.save()
        self.dirty = False
        self.message(f"Saved {self.model.config_path}")

    def main(self):
        entries = [(title, menu) for title, menu in MENUS] + [
            ("Check configuration", "check"), ("Save", "save"), ("Exit", "exit")]
        selected = 0
        while True:
            lines = []
            for title, menu in entries:
                if isinstance(menu, tuple):
                    rows = self.rows(menu)
                    changed = sum(1 for k in rows if k in self.model.values)
                    suffix = f"  ({changed} changed)" if changed else ""
                    lines.append((f"{title}  --->{suffix}", 0))
                else:
                    lines.append((title, curses.A_BOLD))
            self.frame("main menu", lines, selected, 0,
                       "Choices are saved to .config.json. `make config-build` builds the image they describe.")
            key = self.screen.getch()
            if key in (curses.KEY_DOWN, ord("j")):
                selected = min(selected + 1, len(entries) - 1)
            elif key in (curses.KEY_UP, ord("k")):
                selected = max(selected - 1, 0)
            elif key == ord("c"):
                self.show_check()
            elif key == ord("s"):
                self.save()
            elif key in (ord("q"), 27) or (key in (10, 13, curses.KEY_RIGHT) and entries[selected][1] == "exit"):
                if self.dirty:
                    answer = self.prompt("Save changes before leaving? (y/n, anything else cancels)").lower()
                    if answer == "y":
                        self.model.save()
                    elif answer != "n":
                        continue
                return
            elif key in (10, 13, curses.KEY_RIGHT, ord(" ")):
                title, menu = entries[selected]
                if menu == "check":
                    self.show_check()
                elif menu == "save":
                    self.save()
                else:
                    self.submenu(title, menu)


def run(model):
    curses.wrapper(lambda screen: Ui(screen, model).main())
