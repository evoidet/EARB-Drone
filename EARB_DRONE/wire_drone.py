"""Generate EARB Drone wiring layout from the local Wokwi project.
This is a schematic draft, not a validated electrical simulation.
The charger is intentionally left disconnected.
"""
import argparse
import json
from pathlib import Path
import shutil
import sys


def key(s):
    return ''.join(c for c in s.upper().replace('âˆ’', '-').replace('ï¼‹', '+') if c not in ' _')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('diagram', nargs='?', default='diagram.json')
    parser.add_argument('--apply', action='store_true', help='Replace diagram.json after saving a backup outside the project folder')
    args = parser.parse_args()
    path = Path(args.diagram).resolve()
    data = json.loads(path.read_text(encoding='utf-8-sig'))
    parts = {p['id']: p for p in data['parts']}
    # The reviewed layout uses routed buses. Re-running the older point-to-point
    # generator would add duplicate paths and undo its presentation.
    if 'bb2' not in parts and 'bb3' not in parts:
        from check_wiring import check
        print(check(path))
        if not args.apply:
            output = path.with_name('diagram.wired.json')
            if path != output:
                shutil.copy2(path, output)
            print(f'Created: {output}')
        return
    expected = {'esp2': 'wokwi-esp32-devkit-v1', 'imu1': 'wokwi-mpu6050',
                'chip5': 'chip-esp32cam', 'chip6': 'chip-battery', 'chip7': 'chip-boost',
                'chip8': 'chip-tp4056'}
    for i in range(1, 5):
        expected.update({f'q{i}': 'chip-mosfet-n', f'd{i}': 'chip-diode',
                         f'r{i}': 'wokwi-resistor', f'chip{i}': 'chip-dc-motor'})
    for part, kind in expected.items():
        if part not in parts or parts[part]['type'] != kind:
            raise ValueError(f'Expected {part} ({kind}) in diagram.json')
    cache = {}
    def pins(part):
        kind = parts[part]['type'].removeprefix('chip-')
        if kind not in cache:
            file = path.parent / f'{kind}.chip.json'
            raw = json.loads(file.read_text(encoding='utf-8-sig'))['pins']
            cache[kind] = [p for p in raw if isinstance(p, str) and p.strip()]
        return cache[kind]

    def terminal(part, *aliases, optional=False):
        available = pins(part)
        wanted = {key(a) for a in aliases}
        matches = [p for p in available if key(p) in wanted]
        if len(matches) == 1:
            return f'{part}:{matches[0]}'
        if optional and not matches:
            return None
        raise ValueError(f'{part}: expected one of {aliases}; available pins: {available}; matches: {matches}')

    bpos = terminal('chip6', '+', 'P', 'POS', 'PLUS', 'POSITIVE', 'BAT+', 'B+', 'VBAT', 'V+', 'VCC', 'OUT+', 'OUT', 'VOUT', 'BATP', 'VBAT+', 'P+', 'VOUT+', 'VOLTAGE', 'POSITIVE TERMINAL', 'ANODE')
    bneg = terminal('chip6', '-', 'N', 'NEG', 'MINUS', 'NEGATIVE', 'BAT-', 'B-', 'GND', 'V-', 'OUT-', 'BATN', 'VBAT-', 'P-', 'VOUT-', 'NEGATIVE TERMINAL', 'CATHODE')
    binp = terminal('chip7', 'IN+', 'VIN+', 'VIN', 'IN', 'INPUT+', 'INPUT', 'VCC', 'V_IN', 'V_IN+', 'VI+', 'INP', 'VINP')
    bout = terminal('chip7', 'OUT+', 'VOUT+', 'VOUT', 'OUT', 'OUTPUT+', 'OUTPUT', '5V', 'V_OUT', 'V_OUT+', 'VO+', 'OUTP', 'VOUTP')
    bg_common = terminal('chip7', 'GND', 'GROUND', 'COM', optional=True)
    bg_in = terminal('chip7', 'IN-', 'VIN-', 'INPUT-', 'GND_IN', 'IN_GND', 'GNDIN', 'VI-', 'INN', 'VINN', optional=True)
    bg_out = terminal('chip7', 'OUT-', 'VOUT-', 'OUTPUT-', 'GND_OUT', 'OUT_GND', 'GNDOUT', 'VO-', 'OUTN', 'VOUTN', optional=True)
    if not bg_common and not (bg_in and bg_out):
        raise ValueError(f'chip7: cannot identify both ground terminals; available pins: {pins("chip7")}')
    cam_pos = terminal('chip5', '5V', 'VCC', 'VIN', 'VDD', '+5V', 'POWER', '5V_IN')
    cam_gnd = terminal('chip5', 'GND', 'GROUND', 'G', '-')

    wires = data['connections']
    old_count = len(wires)
    existing = {frozenset(w[:2]) for w in wires}
    def wire(a, b, color):
        if a == b:
            raise ValueError(f'Self connection {a}')
        k = frozenset((a,b))
        if k not in existing:
            wires.append([a,b,color,[]]); existing.add(k)
    # All power returns share a common ground. Motor power is not routed via the boost.
    ground = 'esp2:GND.2'
    wire(bneg, ground, 'black')
    wire('esp2:GND.1', ground, 'black')
    wire(bpos, binp, 'red')
    for g in dict.fromkeys(x for x in (bg_common, bg_in, bg_out) if x):
        wire(g, bneg, 'black')
    wire(bout, 'esp2:VIN', 'orange')
    wire(bout, cam_pos, 'orange')
    wire(cam_gnd, ground, 'black')
    wire('esp2:3V3', 'imu1:VCC', 'red')
    wire(ground, 'imu1:GND', 'black')
    wire('esp2:D21', 'imu1:SDA', 'green')
    wire('esp2:D22', 'imu1:SCL', 'blue')
    wire(ground, 'imu1:AD0', 'black')
    for i, gpio in enumerate((25,26,27,14), 1):
        gate = terminal(f'q{i}', 'GATE')
        drain = terminal(f'q{i}', 'DRAIN')
        source = terminal(f'q{i}', 'SOURCE')
        anode = terminal(f'd{i}', 'ANODE')
        cathode = terminal(f'd{i}', 'CATHODE')
        mp = terminal(f'chip{i}', 'M+')
        mn = terminal(f'chip{i}', 'M-')
        wire(f'esp2:D{gpio}', gate, ('green','blue','purple','cyan')[i-1])
        wire(gate, f'r{i}:1', 'green')
        wire(f'r{i}:2', ground, 'black')
        wire(source, ground, 'black')
        wire(bpos, mp, 'red')
        wire(drain, mn, 'gray')
        wire(anode, mn, 'gray')
        wire(cathode, mp, 'red')
    # Deliberately do not attach TP4056 to the flight battery.
    # Check endpoints reference real parts and charger remains isolated.
    for a,b,*_ in wires:
        for endpoint in (a,b):
            if endpoint.split(':',1)[0] not in parts:
                raise ValueError(f'Unknown endpoint {endpoint}')
            if endpoint.startswith('chip8:'):
                raise ValueError('Charger already wired; disconnect it before generating this flight-only layout')
    # Leave existing part placement and all existing connections intact.
    output = path.with_name('diagram.wired.json')
    if args.apply:
        backup = path.parent.parent / f'{path.parent.name}-diagram.before-wiring.json'
        if not backup.exists():
            shutil.copy2(path, backup)
        output = path
        print(f'Backup: {backup}')
    output.write_text(json.dumps(data, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    print(f'Created: {output}')
    print(f'{len(parts)} parts; {len(wires)-old_count} new wires; {len(wires)} total.')
    print('Power pin mapping:', bpos, bneg, binp, bout, bg_common, bg_in, bg_out, cam_pos, cam_gnd)
    print('Schematic draft only. Do not use for real assembly or run as an electrical power simulation.')

if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as exc:
        sys.exit(f'Wiring not saved: {exc}')
