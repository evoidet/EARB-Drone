"""Validate and copy the reviewed ESP32-S3 EARB-Drone wiring diagram.

The canonical routes are stored in diagram.json. This tool never adds a
second MCU and never connects the bench-only charger.
"""
import argparse
from pathlib import Path
import shutil
import sys

from check_wiring import check


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("diagram", nargs="?", default="diagram.json")
    parser.add_argument("--apply", action="store_true",
                        help="Validate in place; no rewrite is needed for the canonical diagram")
    args = parser.parse_args()
    path = Path(args.diagram).resolve()
    print(check(path))
    if args.apply:
        print(f"Validated in place: {path.name}")
        return
    output = path.with_name("diagram.wired.json")
    if path != output:
        shutil.copy2(path, output)
    print(f"Created validated copy: {output.name}")
    print("Camera model is a passive footprint; no video stream is simulated.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as exc:
        sys.exit(f"Wiring not saved: {exc}")
