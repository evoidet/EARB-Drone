"""Validate the canonical diagnostic diagram without creating duplicate files."""
import argparse
from pathlib import Path
from check_wiring import check

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    project_root = Path(__file__).resolve().parent.parent
    parser.add_argument("diagram", nargs="?", default=str(project_root / "diagram.json"))
    parser.add_argument("--apply", action="store_true", help="Validate in place; no rewrite")
    args = parser.parse_args()
    print(check(Path(args.diagram)))
