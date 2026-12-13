"""Rebuild the custom components registered in wokwi.toml (Python 3.11+)."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import tomllib


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", help="Path to wokwi-cli")
    args = parser.parse_args()
    cli = args.cli or shutil.which("wokwi-cli")
    if not cli and os.name == "nt":
        local = Path(os.environ["LOCALAPPDATA"]) / "WokwiCLI/wokwi-cli.exe"
        if local.is_file():
            cli = str(local)
    if not cli:
        parser.error("Install wokwi-cli or supply its path with --cli")

    with (root / "wokwi.toml").open("rb") as file:
        chips = tomllib.load(file)["chip"]
    with tempfile.TemporaryDirectory(dir=root) as staging:
        for chip in chips:
            output = root / chip["binary"]
            subprocess.run([cli, "chip", "compile", str(output.with_suffix(".c")),
                            "-o", str(Path(staging) / output.name)], check=True)
        for chip in chips:
            output = root / chip["binary"]
            (Path(staging) / output.name).replace(output)


if __name__ == "__main__":
    main()
