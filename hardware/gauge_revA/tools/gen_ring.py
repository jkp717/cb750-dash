"""Generate the LED ring board Rev A KiCad schematic (draft), reusing gen_gauge.py's sheet builder.

One sheet: J1 board-to-board header (mates with the gauge's J8), 51 addressable RGB LEDs (6 indicators first, then the
45-LED RPM bar), one 100 nF per LED, bulk caps, and the VEML7700 ambient light sensor.

Files that already exist are never overwritten (they may have been edited in KiCad); --force overwrites (fresh drafts).

Usage: py -3 -I gen_ring.py <brain_revA dir> <gauge_revA dir> <ring_revA out dir> [--force]
       (writes the intended netlist to %TEMP%/cb750_ring_intended_nets.json for checknet.py)
"""
import json, os, sys, tempfile, uuid

FORCE = '--force' in sys.argv
BRAIN, GAUGE, OUT = [a for a in sys.argv[1:] if a != '--force'][:3]
sys.argv = [sys.argv[0], BRAIN, GAUGE] + (['--force'] if FORCE else [])
sys.path.insert(0, os.path.dirname(__file__))
import gen_gauge as gg  # loads the symbol library (incl. symbols edited in the gauge sheets)

gg.PROJECT = 'cb750_ring'
gg.NS = uuid.UUID('3f0a7c52-9d1b-4b8e-a6c1-5e2d7b9f1c03')
gg.ROOT_UUID = gg.U('root')
gg.OUT = OUT
gg.DATE = '2026-12-10'
gg.FORCE = FORCE

# ---------------------------------------------------------------------------------------------- symbols
# XL-1515RGBC-2812B (Xinglight, LCSC C48586673): WS2812B-compatible, 1.55 x 1.5 x 0.65 mm.
# Pins per the datasheet (page 11): 1 DO, 2 GND, 3 DI, 4 VDD. 5 mA per colour (15 mA per LED at full white).
gg.LIB['XL-1515RGBC'] = gg.box_sym('XL-1515RGBC', 'D', 10.16, 7.62, left=[('3', 'DIN')], right=[('1', 'DOUT')],
                                   top=[('4', 'VDD')], bottom=[('2', 'GND')])
# VEML7700 (Vishay datasheet Rev. 1.8, 28-Nov-2024): 1 SCL, 2 VDD, 3 GND, 4 SDA; I2C address 0x10 (fixed)
gg.LIB['VEML7700'] = gg.box_sym('VEML7700', 'U', 12.7, 7.62, left=[('4', 'SDA'), ('1', 'SCL')], top=[('2', 'VDD')],
                                bottom=[('3', 'GND')])
gg.LIB['HDR_1x07'] = gg.box_sym('HDR_1x07', 'J', 7.62, 20.32, right=[(str(i), str(i)) for i in range(1, 8)])

FP = dict(
    LED1515='custom:Xinglight_XL-1515RGBC-WS2812B',
    C0402='Capacitor_SMD:C_0402_1005Metric', C0603='Capacitor_SMD:C_0603_1608Metric',
    R0402='Resistor_SMD:R_0402_1005Metric',
    VEML='custom:Vishay_VEML7700-TT',
    HDR='Connector_PinHeader_2.00mm:PinHeader_1x07_P2.00mm_Vertical',
)
fp = lambda k, mpn='', desc='': {'Footprint': FP[k], 'MPN': mpn, 'Description': desc}

# Chain order: J1 (right slot, ~+121 deg) -> right indicators -> left indicators -> RPM bar left to right; the last RPM
# LED (+108 deg) sits next to J1, so the DOUT return is short. Angles from 12 o'clock, clockwise positive.
CHAIN = ([('Right turn', 134), ('High beam', 143), ('Oil temperature', 152),
          ('Left turn', -134), ('Neutral', -143), ('Oil pressure', -152)]
         + [(f'RPM {k + 1}', round(-108 + k * 216 / 44, 2)) for k in range(45)])


class RingSheet(gg.Sheet):
    def write(self):
        path = os.path.join(OUT, self.fname)
        fresh = FORCE or not os.path.exists(path)
        nets = super().write()
        if fresh:
            t = open(path, encoding='utf-8').read().replace('CB750K Gauge board - ', 'CB750K LED ring board - ')
            open(path, 'w', encoding='utf-8', newline='\n').write(t)
        return nets


def ring_sheet():
    s = RingSheet('ring.kicad_sch', 'LEDs, light sensor, link to the gauge', 2, gg.U('sheet', 'ring'))
    s.text('LED ring board Rev A. C-shaped, ~4.4 mm wide (r 37.6-42.0 mm), in front of the gauge main board around the\n'
           'display glass, inside the 3.5 in tube. Assembled by JLCPCB (LEDs are an Extended part). Decisions: ../gauge_revA/README.md.\n'
           'Chain: J1 -> 6 indicators (right group, then left group) -> RPM bar from -108 deg to +108 deg -> DOUT back to J1.\n'
           'LED current 5 mA per colour: 51 LEDs at full white ~0.8 A from +5V_LED.',
           20, 15)

    # J1 + bulk + sensor (top band)
    s.part('HDR_1x07', 'J1', 'To gauge J8', 30, 52,
           {'1': '+5V', '2': 'GND', '3': 'DAT1', '4': 'DAT52', '5': '+3V3', '6': 'SDA', '7': 'SCL'},
           fp('HDR', 'Samtec TMM-107 (pin length TBD)', '2.0 mm 1x7 header, back side, mates with gauge J8 (SMM-107): '
              '1 +5V_LED, 2 GND, 3 LED data in, 4 DOUT return, 5 3V3, 6 SDA, 7 SCL'))
    for k, net in enumerate(('+5V', 'GND', '+3V3')):  # power arrives through J1: tell ERC it's driven
        s.flag(net, 20 + 16 * k, 72)
    for k, (ref, where) in enumerate((('C52', 'between right turn and high beam'),
                                         ('C53', 'between high beam and oil temp'),
                                         ('C54', 'between left turn and neutral'))):
        s.part('C', ref, '10uF 10V X5R', 70 + 14 * k, 50, {'1': '+5V', '2': 'GND'}, fp('C0603', '', f'5 V bulk, {where}'))
    s.text('VEML7700 faces forward through the bezel window (left slot, ~-121 deg). 3V3 from the gauge;\n'
           'R1/C56 per Vishay for a noisy supply (3V3 runs ~230 deg along the ring next to the LED supply).\n'
           'I2C pull-ups are on the gauge board (4.7k). Address 0x10.', 140, 33)
    s.part('R', 'R1', '10R', 150, 50, {'1': '+3V3', '2': 'VDD_ALS'}, fp('R0402', '', 'Sensor supply filter'))
    s.part('C', 'C55', '100nF', 168, 58, {'1': 'VDD_ALS', '2': 'GND'}, fp('C0402', '', 'Sensor decoupling'))
    s.part('C', 'C56', '10uF 10V X5R', 186, 58, {'1': 'VDD_ALS', '2': 'GND'}, fp('C0603', '', 'Sensor supply filter'))
    s.part('VEML7700', 'U1', 'VEML7700-TT', 205, 54, {'4': 'SDA', '1': 'SCL', '2': 'VDD_ALS', '3': 'GND'},
           fp('VEML', 'VEML7700-TT', 'Ambient light sensor, I2C 0x10, top view (faces forward)'))

    # LEDs: 10 per row; LED n takes DATn in and gives DAT(n+1) out
    for n, (name, ang) in enumerate(CHAIN, 1):
        col, row = (n - 1) % 10, (n - 1) // 10
        x, y = 22 + 40 * col, 95 + 32 * row
        s.part('XL-1515RGBC', f'D{n}', 'XL-1515RGBC-2812B', x, y,
               {'3': f'DAT{n}', '1': f'DAT{n + 1}', '4': '+5V', '2': 'GND'},
               fp('LED1515', 'XL-1515RGBC-2812B', f'{name} ({ang:+g} deg)'))
        s.part('C', f'C{n}', '100nF', x + 22, y + 8, {'1': '+5V', '2': 'GND'}, fp('C0402', '', f'D{n} decoupling'))
    return s


def root_sheet(sub):
    path = os.path.join(OUT, gg.PROJECT + '.kicad_sch')
    fresh = FORCE or not os.path.exists(path)
    gg.root_sheet([sub])
    if fresh:
        t = open(path, encoding='utf-8').read()
        t = t.replace('CB750K Gauge board - Top level', 'CB750K LED ring board - Top level')
        i = t.index('(text "') + 7
        j = t.index('"', i)
        t = t[:i] + ('LED ring board Rev A (draft). Mates with the gauge board (J8). Decisions: ../gauge_revA/README.md, '
                     'section Ring board.') + t[j:]
        open(path, 'w', encoding='utf-8', newline='\n').write(t)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    sub = ring_sheet()
    nets = sub.write()
    root_sheet(sub)
    gg.project_file([sub])
    import shutil
    if gg.may_write(os.path.join(OUT, gg.PROJECT + '.kicad_dru')):
        shutil.copy(os.path.join(GAUGE, 'cb750_gauge.kicad_dru'), os.path.join(OUT, gg.PROJECT + '.kicad_dru'))
    if gg.may_write(os.path.join(OUT, 'fp-lib-table')):
        open(os.path.join(OUT, 'fp-lib-table'), 'w', newline='\n').write('\n'.join([
            '(fp_lib_table', '  (version 7)',
            '  (lib (name "custom")(type "KiCad")(uri "${KIPRJMOD}/custom.pretty")(options "")(descr "Ring board custom footprints"))',
            ')', '']))
    json.dump({f'{r}.{p}': n for (r, p), n in nets.items()},
              open(os.path.join(tempfile.gettempdir(), 'cb750_ring_intended_nets.json'), 'w'), indent=1)
    print('wrote', OUT)
