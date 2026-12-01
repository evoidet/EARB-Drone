"""Verify the diagram's wire nets and local chip bindings, without running Wokwi."""
from collections import defaultdict
import json
from pathlib import Path
import sys
import tomllib


def expected_circuit():
    parts = dict(esp2="wokwi-esp32-devkit-v1", imu1="wokwi-mpu6050",
                 chip5="chip-esp32cam", chip6="chip-battery", chip7="chip-boost",
                 chip8="chip-tp4056")
    nets = {
        "battery": {"chip6:OUT", "chip7:VIN_P"},
        "ground": {"chip6:GND", "chip7:VIN_N", "chip7:VOUT_N", "chip5:GND",
                   "esp2:GND.1", "esp2:GND.2", "imu1:GND", "imu1:AD0"},
        "5V": {"chip7:VOUT_P", "esp2:VIN", "chip5:5V"},
        "3V3": {"esp2:3V3", "imu1:VCC"},
        "SDA": {"esp2:D21", "imu1:SDA"},
        "SCL": {"esp2:D22", "imu1:SCL"},
    }
    for i, gpio in enumerate((25, 26, 27, 14), start=1):
        parts.update({f"q{i}": "chip-mosfet-n", f"d{i}": "chip-diode",
                      f"r{i}": "wokwi-resistor", f"chip{i}": "chip-dc-motor"})
        nets["battery"].update((f"chip{i}:M+", f"d{i}:CATHODE"))
        nets["ground"].update((f"q{i}:SOURCE", f"r{i}:1"))
        nets[f"PWM{i}"] = {f"esp2:D{gpio}", f"q{i}:GATE", f"r{i}:2"}
        nets[f"drain{i}"] = {f"q{i}:DRAIN", f"chip{i}:M-", f"d{i}:ANODE"}
    return parts, nets


def check(path):
    diagram = json.loads(path.read_bytes())
    with (path.parent / "wokwi.toml").open("rb") as file:
        chips = tomllib.load(file)["chip"]
    parts, nets = expected_circuit()
    actual = {part["id"]: part for part in diagram["parts"]}
    if len(actual) != len(diagram["parts"]):
        raise ValueError("Duplicate part ID")
    electrical = {key: p["type"] for key, p in actual.items() if p["type"] != "wokwi-text"}
    if electrical != parts:
        raise ValueError("Electrical component IDs or types differ from the design")
    custom_types = {v[5:] for v in parts.values() if v.startswith("chip-")}
    if len(chips) != len(custom_types) or {chip["name"] for chip in chips} != custom_types:
        raise ValueError("Wokwi chip registrations differ from placed model types")

    pins = {}
    for chip in chips:
        binary = path.parent / chip["binary"]
        pins["chip-" + chip["name"]] = json.loads(binary.with_suffix(".json").read_bytes())["pins"]
        if binary.read_bytes()[:8] != b"\0asm\x01\0\0\0":
            raise ValueError(f"Invalid WebAssembly header in {binary.name}")
    graph = defaultdict(set)
    for a, b, *_ in diagram["connections"]:
        for endpoint in (a, b):
            part, pin = endpoint.split(":", 1)
            kind = parts[part]
            if kind in pins and (not pin or pin not in pins[kind]):
                raise ValueError(f"Unknown pin {endpoint}")
        if a == b or b in graph[a]:
            raise ValueError(f"Self or duplicate wire {a} to {b}")
        graph[a].add(b)
        graph[b].add(a)
    for i in range(1, 5):
        if str(actual[f"r{i}"]["attrs"]["value"]) != "10000":
            raise ValueError(f"r{i} must be 10 kΩ")
    expected_pins = set.union(*nets.values())
    if set(graph) != expected_pins:
        raise ValueError(f"Unexpected or missing terminals: {sorted(set(graph) ^ expected_pins)}")
    for name, terminals in nets.items():
        visited = set()
        stack = [min(terminals)]
        while stack:
            pin = stack.pop()
            if pin not in visited:
                visited.add(pin)
                stack.extend(graph[pin] - visited)
        if visited != terminals:
            raise ValueError(f"{name} has an open or crossed net: {sorted(visited ^ terminals)}")
    return f"{len(electrical)} electrical parts, {len(chips)} chip types, {len(nets)} nets, charger isolated"


if __name__ == "__main__":
    try:
        print(check(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name("diagram.json")))
    except (OSError, KeyError, ValueError) as error:
        sys.exit(f"Wiring check failed: {error}")
