#!/usr/bin/env python3
"""Dependencies point from specific to general: ds <- dsi <- games/<name>. Fails on an include or a namespace that
points the other way."""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
LAYERS = ["ds", "dsi", "games"]  # general to specific
SOURCE = {".c", ".h", ".cpp", ".hpp"}
# Namespaces that belong to a more specific layer than ds.
DSI_NAMES = re.compile(r"\b(dsi|dsiware|vnand)::")


def files(layer):
    return [p for p in (ROOT / layer).rglob("*") if p.suffix in SOURCE]


def main():
    owner = {}
    for rank, layer in enumerate(LAYERS):
        for p in files(layer):
            owner[p.name] = rank
    bad = []
    for rank, layer in enumerate(LAYERS):
        for p in files(layer):
            for number, line in enumerate(p.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                where = f"{p.relative_to(ROOT).as_posix()}:{number}"
                found = re.match(r'\s*#\s*include\s+"([^"]+)"', line)
                if found:
                    name = pathlib.PurePosixPath(found.group(1)).name
                    if owner.get(name, rank) > rank:
                        bad.append(f"{where}: {layer} includes {name} from {LAYERS[owner[name]]}")
                elif rank == 0 and DSI_NAMES.search(line.split("//")[0]):
                    bad.append(f"{where}: ds uses a dsi name")
    for message in bad:
        print(message)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
