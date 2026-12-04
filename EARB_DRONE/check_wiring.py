"""Check JOY-IT diagnostic diagram topology, not physical behavior."""
from collections import defaultdict
from pathlib import Path
import json
import sys
import tomllib


def check(path):
    path = Path(path)
    data = json.loads(path.read_text(encoding="utf-8-sig"))
    parts = {p["id"]: p for p in data["parts"]}
    if len(parts) != len(data["parts"]):
        raise ValueError("Duplicate part ID")
    boards = [p for p in parts.values() if p["type"].startswith(("board-", "wokwi-esp32"))]
    if len(boards) != 1 or boards[0]["type"] != "board-esp32-devkit-c-v4":
        raise ValueError("Expected one classic ESP32 proxy")
    if any(p["type"] in ("chip-ov2640", "chip-esp32cam") for p in parts.values()):
        raise ValueError("No separate camera model is allowed")
    with (path.parent / "wokwi.toml").open("rb") as f:
        chips = tomllib.load(f)["chip"]
    if {c["name"] for c in chips} != {p["type"][5:] for p in parts.values() if p["type"].startswith("chip-")}:
        raise ValueError("Custom chip registrations mismatch")
    graph = defaultdict(set)
    for a,b,*_ in data["connections"]:
        if a == b or b in graph[a]:
            raise ValueError("Duplicate or self wire")
        for endpoint in (a,b):
            if endpoint.split(":",1)[0] not in parts:
                raise ValueError("Unknown component: " + endpoint)
        graph[a].add(b); graph[b].add(a)
    nets = [
        {"chip6:OUT", "chip7:VIN_P"},
        {"chip7:VOUT_P", "esp1:5V"},
        {"esp1:3V3", "imu1:VCC"},
        {"esp1:13", "imu1:SDA"},
        {"esp1:14", "imu1:SCL"},
    ]
    ground = {"chip6:GND", "chip7:VIN_N", "chip7:VOUT_N", "esp1:GND.1", "imu1:GND", "imu1:AD0"}
    for i in range(1,5):
        if parts[f"r{i}"]["attrs"]["value"] != "10000":
            raise ValueError("Incorrect pull-down")
        ground.update({f"q{i}:SOURCE", f"r{i}:1"})
        nets.extend([{f"q{i}:GATE", f"r{i}:2"},
                     {f"q{i}:DRAIN", f"chip{i}:M-", f"d{i}:ANODE"},
                     {f"chip{i}:M+", f"d{i}:CATHODE"}])
    nets.append(ground)
    if set(graph) != set.union(*nets):
        raise ValueError("Missing or extra terminal")
    for expected in nets:
        visited = set(); todo = [next(iter(expected))]
        while todo:
            pin = todo.pop()
            if pin not in visited:
                visited.add(pin); todo.extend(graph[pin]-visited)
        if visited != expected:
            raise ValueError("Open or crossed net: " + str(expected ^ visited))
    return "PASS: one ESP32 proxy; IMU GPIO13/14; motors unpowered; charger isolated; topology only"

if __name__ == "__main__":
    try:
        print(check(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name("diagram.json")))
    except (OSError, ValueError, KeyError) as e:
        sys.exit(f"FAIL: {e}")
