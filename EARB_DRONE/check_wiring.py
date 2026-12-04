"""Verify the single-MCU ESP32-S3 diagram without claiming camera simulation."""
from collections import defaultdict
import json
from pathlib import Path
import sys
import tomllib


CAMERA_PINS = {
    "SIOD": 4, "SIOC": 5, "VSYNC": 6, "HREF": 7,
    "D2": 8, "D1": 9, "D3": 10, "D0": 11, "D4": 12,
    "PCLK": 13, "XCLK": 15, "D7": 16, "D6": 17, "D5": 18,
}
MOTOR_PINS = (39, 40, 41, 42)
FORBIDDEN_GPIO = {0, 3, 19, 20, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 45, 46}


def expected_circuit():
    parts = {
        "esp1": "board-esp32-s3-devkitc-1",
        "cam1": "chip-ov2640",
        "imu1": "wokwi-mpu6050",
        "chip6": "chip-battery",
        "chip7": "chip-boost",
        "chip8": "chip-tp4056",
    }
    nets = {
        "battery": {"chip6:OUT", "chip7:VIN_P"},
        "ground": {"chip6:GND", "chip7:VIN_N", "chip7:VOUT_N",
                   "esp1:GND.1", "esp1:GND.2", "cam1:GND",
                   "imu1:GND", "imu1:AD0"},
        "5V": {"chip7:VOUT_P", "esp1:5V"},
        "3V3": {"esp1:3V3.1", "imu1:VCC", "cam1:3V3"},
        "MPU_SDA": {"esp1:1", "imu1:SDA"},
        "MPU_SCL": {"esp1:2", "imu1:SCL"},
    }
    for signal, gpio in CAMERA_PINS.items():
        nets[f"CAM_{signal}"] = {f"esp1:{gpio}", f"cam1:{signal}"}
    for i, gpio in enumerate(MOTOR_PINS, start=1):
        parts.update({f"q{i}": "chip-mosfet-n", f"d{i}": "chip-diode",
                      f"r{i}": "wokwi-resistor", f"chip{i}": "chip-dc-motor"})
        nets["battery"].update((f"chip{i}:M+", f"d{i}:CATHODE"))
        nets["ground"].update((f"q{i}:SOURCE", f"r{i}:1"))
        nets[f"PWM{i}"] = {f"esp1:{gpio}", f"q{i}:GATE", f"r{i}:2"}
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
    electrical = {key: p["type"] for key, p in actual.items()
                  if p["type"] != "wokwi-text"}
    if electrical != parts:
        raise ValueError("Electrical component IDs or types differ from the design")
    if sum(kind.startswith(("board-", "wokwi-esp32")) for kind in electrical.values()) != 1:
        raise ValueError("Design must contain exactly one microcontroller board")

    used_gpio = set(CAMERA_PINS.values()) | set(MOTOR_PINS) | {1, 2}
    conflict = used_gpio & FORBIDDEN_GPIO
    if conflict:
        raise ValueError(f"Used GPIO conflicts with boot/USB/OPI PSRAM: {sorted(conflict)}")
    if len(used_gpio) != len(CAMERA_PINS) + len(MOTOR_PINS) + 2:
        raise ValueError("GPIO assignments overlap")

    custom_types = {v[5:] for v in parts.values() if v.startswith("chip-")}
    if len(chips) != len(custom_types) or {chip["name"] for chip in chips} != custom_types:
        raise ValueError("Wokwi chip registrations differ from placed model types")
    pins = {}
    for chip in chips:
        binary = path.parent / chip["binary"]
        pins["chip-" + chip["name"]] = json.loads(
            binary.with_suffix(".json").read_bytes())["pins"]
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
            raise ValueError(f"r{i} must be 10 kOhm")
    if any(endpoint.startswith("chip8:") for endpoint in graph):
        raise ValueError("TP5100 placeholder must remain disconnected")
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
    return (f"{len(electrical)} electrical parts, one MCU, {len(chips)} chip types, "
            f"{len(nets)} nets, charger isolated, GPIO conflicts: none")


if __name__ == "__main__":
    try:
        print(check(Path(sys.argv[1]) if len(sys.argv) > 1
                    else Path(__file__).with_name("diagram.json")))
    except (OSError, KeyError, ValueError) as error:
        sys.exit(f"Wiring check failed: {error}")
