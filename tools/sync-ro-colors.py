#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Copy the Ro colour tokens the app needs from a Ro-Theme checkout.

Ro-ASD MediaWriter takes its colours from the system on Ro-ASD. On Windows and other
desktops it uses this embedded copy of the Ro palette, which must not drift from Ro-Theme:

    tools/sync-ro-colors.py --theme ../Ro-Theme           # rewrite the copy
    tools/sync-ro-colors.py --theme ../Ro-Theme --check   # fail if it is stale (CI)
"""
import argparse
import json
import pathlib
import sys

OUTPUT = pathlib.Path(__file__).resolve().parent.parent / "src/app/data/theme/ro-colors.json"
KEYS = ("bg", "bgAlt", "surface", "border", "controlBorder", "text", "textSecondary", "disabled",
        "accent", "selectionText", "link", "visited", "positive", "negative")


def build(theme: pathlib.Path) -> str:
    version = (theme / "VERSION").read_text().strip()
    data = {"source": "Project-Ro-ASD/Ro-Theme core/tokens", "version": version}
    for scheme in ("light", "dark"):
        tokens = json.loads((theme / f"core/tokens/colors.{scheme}.json").read_text())
        data[scheme] = {key: tokens[key] for key in KEYS}
    return json.dumps(data, indent=2) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--theme", type=pathlib.Path, required=True, help="Ro-Theme checkout")
    parser.add_argument("--check", action="store_true", help="only compare, do not write")
    args = parser.parse_args()
    expected = build(args.theme)
    if args.check:
        if OUTPUT.read_text() != expected:
            print(f"{OUTPUT} differs from Ro-Theme; run tools/sync-ro-colors.py --theme <Ro-Theme>", file=sys.stderr)
            return 1
        print("Ro colours are in sync with Ro-Theme", json.loads(expected)["version"])
        return 0
    OUTPUT.write_text(expected)
    return 0


if __name__ == "__main__":
    sys.exit(main())
