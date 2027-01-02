#!/usr/bin/env python3
"""Patch an extracted catalogue helper so its C++ camera receives native output dimensions."""
from __future__ import annotations
import re
import sys
from pathlib import Path

def main() -> int:
    root = Path(sys.argv[1] if len(sys.argv) > 1 else "style-output").resolve()
    candidates = []
    for pattern in ("tools/render.py", "tools/print_study.py"):
        candidates.extend(root.rglob(pattern))
    if not candidates:
        raise SystemExit(f"No supported C++ render helper found in {root}")

    patched = 0
    for path in sorted(set(candidates)):
        text = path.read_text(encoding="utf-8")
        original = text

        if "--height" not in text:
            width_arg = re.search(r"(?m)^(\s*)p\.add_argument\(['\"]--width['\"].*\)$", text)
            if not width_arg:
                continue
            indent = width_arg.group(1)
            insertion = (
                width_arg.group(0)
                + "\n"
                + indent
                + "p.add_argument('--height', type=int, default=None, help='Native output height; defaults to 16:9.')"
            )
            text = text[:width_arg.start()] + insertion + text[width_arg.end():]

        new_dimensions, count = re.subn(
            r"(?m)^([ \t]*)W\s*,\s*H\s*=\s*a\.width\s*,\s*a\.width\s*\*\s*9\s*//\s*16\s*$",
            r"\1W,H=a.width,(a.height if a.height is not None else a.width*9//16)",
            text,
            count=1,
        )
        if count:
            text = new_dimensions

        # The original helper required 32-pixel width alignment for the landscape library.
        # Native portrait dimensions such as 1080x1920 are valid with even dimensions.
        text, count = re.subn(
            r"(?m)^([ \t]*)if W<64 or W%32:p\.error\([^\n]*\)$",
            r"\1if W<64 or H<64 or W%2 or H%2:p.error('Choose even width and height, each at least 64 pixels.')",
            text,
            count=1,
        )

        if "W,H=a.width,(a.height if a.height is not None else a.width*9//16)" not in text:
            continue
        if text != original:
            path.write_text(text, encoding="utf-8")
            patched += 1

    if patched == 0:
        # A helper might already have height support. Verify at least one can accept it.
        compatible = [
            p for p in set(candidates)
            if "--height" in p.read_text(encoding="utf-8")
            and "a.height" in p.read_text(encoding="utf-8")
        ]
        if not compatible:
            raise SystemExit("Could not add --height to the extracted C++ renderer; refusing a post-render crop.")
    print(f"Native dimension support ready ({patched} helper file(s) patched).")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
