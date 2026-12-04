"""Validate the canonical diagnostic diagram without creating duplicate files."""
import argparse
from pathlib import Path
from check_wiring import check

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("diagram", nargs="?", default=str(Path(__file__).with_name("diagram.json")))
    parser.add_argument("--apply", action="store_true", help="Validate in place; no rewrite")
    args = parser.parse_args()
    print(check(Path(args.diagram)))
