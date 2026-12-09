"""Generate the gauge Rev A KiCad schematic (draft): power sheet, MCU + flash sheet.

Style follows the brain board: symbols embedded in each sheet (lib "gauge:"), all pins passive, global labels for
nets shared between sheets, power symbols for GND/+5V/+3V3. Every pin gets a short wire stub ending in a label or
power symbol, so the netlist is unambiguous and easy to check; tidy the drawing in KiCad afterwards.

Files that already exist are never overwritten (they may have been edited in KiCad); only new sheets are written,
and they reuse any symbol already embedded in an existing sheet. --force overwrites everything (fresh drafts only).

Usage: py -3.13 gen_gauge.py <brain_revA dir> <out dir> [--force]   (writes the intended netlist to %TEMP%/cb750_gauge_intended_nets.json for checknet.py)
"""
import json, os, re, sys, tempfile, uuid
sys.path.insert(0, os.path.dirname(__file__))
import sx

FORCE = '--force' in sys.argv
BRAIN, OUT = [a for a in sys.argv[1:] if a != '--force'][:2]
PROJECT = 'cb750_gauge'
NS = uuid.UUID('6b1f0c1e-4c6e-4d1e-9a51-0c7a5e0a9b01')
U = lambda *k: str(uuid.uuid5(NS, '/'.join(map(str, k))))
ROOT_UUID = U('root')
DATE = '2026-12-09'
GRID = 1.27
snap = lambda v: round(round(v / GRID) * GRID, 2)

# ---------------------------------------------------------------------------------------------- symbols
brain_src = ''.join(open(os.path.join(BRAIN, f), encoding='utf-8').read()
                    for f in os.listdir(BRAIN) if f.endswith('.kicad_sch'))


def brain_sym(name, new=None):
    s = sx.find_symbol_def(brain_src, 'brain:' + name)
    assert s, name
    new = new or name
    s = s.replace('(symbol "brain:' + name + '"', '(symbol "gauge:' + new + '"', 1)
    if new != name:
        s = re.sub(r'\(symbol "' + re.escape(name) + r'_(\d)_(\d)"', lambda m: f'(symbol "{new}_{m[1]}_{m[2]}"', s)
    return s


def power_sym(name):
    s = sx.find_symbol_def(brain_src, 'power:' + name)
    assert s, name
    return s


def eff(size=1.27, hide=False, justify=None):
    j = f'\n\t\t\t\t(justify {justify})' if justify else ''
    return f'(effects\n\t\t\t\t(font\n\t\t\t\t\t(size {size} {size})\n\t\t\t\t){j}\n\t\t\t)' + ('\n\t\t\t(hide yes)' if hide else '')


def box_sym(name, ref, w, h, left=(), right=(), bottom=(), top=()):
    """Rectangle symbol, passive pins. left/right lists of (num, name) from top; bottom/top from left. Pin pitch 2.54.
    A None entry leaves an empty pin slot (keeps power-symbol stubs of neighbouring pins apart)."""
    pins = []
    def put(lst, side):
        n = len(lst)
        for i, e in enumerate(lst):
            if e is None:
                continue
            num, pname = e
            if side in ('L', 'R'):
                y = (n - 1) * 1.27 - i * 2.54
                x = -w / 2 - 2.54 if side == 'L' else w / 2 + 2.54
                ang = 0 if side == 'L' else 180
            else:
                x = -(n - 1) * 1.27 + i * 2.54
                y = -h / 2 - 2.54 if side == 'B' else h / 2 + 2.54
                ang = 90 if side == 'B' else 270
            pins.append((num, pname, x, y, ang))
    put(left, 'L'); put(right, 'R'); put(bottom, 'B'); put(top, 'T')
    pin_txt = ''.join(f'''
				(pin passive line
					(at {x:g} {y:g} {a})
					(length 2.54)
					(name "{pn}"
						(effects
							(font
								(size 1.27 1.27)
							)
						)
					)
					(number "{num}"
						(effects
							(font
								(size 1.27 1.27)
							)
						)
					)
				)''' for num, pn, x, y, a in pins)
    def prop(k, v, y, hide):
        return f'''
			(property "{k}" "{v}"
				(at 0 {y:g} 0)
				(show_name no)
				(do_not_autoplace no){chr(10) + chr(9)*4 + '(hide yes)' if hide else ''}
				(effects
					(font
						(size 1.27 1.27)
					)
				)
			)'''
    return f'''(symbol "gauge:{name}"
			(pin_names
				(offset 1.016)
			)
			(exclude_from_sim no)
			(in_bom yes)
			(on_board yes)
			(in_pos_files yes)
			(duplicate_pin_numbers_are_jumpers no){prop("Reference", ref, h/2 + 1.27, False)}{prop("Value", name, -h/2 - 1.27, False)}{prop("Footprint", "", 0, True)}{prop("Datasheet", "", 0, True)}{prop("Description", "", 0, True)}{prop("MPN", "", 0, True)}
			(symbol "{name}_0_1"
				(rectangle
					(start {-w/2:g} {h/2:g})
					(end {w/2:g} {-h/2:g})
					(stroke
						(width 0.254)
						(type default)
					)
					(fill
						(type background)
					)
				)
			)
			(symbol "{name}_1_1"{pin_txt}
			)
			(embedded_fonts no)
		)'''


LIB = {
    'R': brain_sym('R'), 'C': brain_sym('C'), 'CP': brain_sym('CP'), 'L': brain_sym('L'), 'F': brain_sym('F'),
    'D_TVS_Bi': brain_sym('D_TVS_Bi'), 'DS': brain_sym('DS'), 'TP': brain_sym('TP'),
    'WIRE_PADS_4': brain_sym('WIRE_PADS_4'), 'LM74700-Q1': brain_sym('LM74700-Q1'),
    'NMOS_LFPAK56': brain_sym('NMOS_LFPAK56'),
    'LMR16030': box_sym('LMR16030', 'U', 15.24, 17.78,
                        left=[('2', 'VIN'), ('3', 'EN'), ('4', 'RT/SYNC'), ('5', 'FB')],
                        right=[('1', 'BOOT'), ('8', 'SW'), ('6', 'PGOOD')],
                        bottom=[('7', 'GND'), ('9', 'EP')]),
    'AP7361C': box_sym('AP7361C', 'U', 12.7, 7.62, left=[('1', 'IN')], right=[('3', 'OUT')], bottom=[('2', 'GND')]),
    'SPI_MEM_SOIC8': brain_sym('SPI_MEM_SOIC8'), 'TC2030_SWD': brain_sym('TC2030_SWD'),
    'XTAL_4PIN': brain_sym('XTAL_4PIN'), 'LED': brain_sym('LED'),
    'MCP2542FD': brain_sym('MCP2542FD'), 'NUP2105L': brain_sym('NUP2105L'),
    # BTS7200-2EPA (PG-TSDSO-14-22, datasheet Rev 1.11 table 2): EP (pad 15) = VS, 7/11 not bonded
    'BTS7200-2EPA': box_sym('BTS7200-2EPA', 'U', 20.32, 20.32,
                            left=[('2', 'IN0'), ('6', 'IN1'), ('3', 'DEN'), ('5', 'DSEL'), None, ('4', 'IS'), ('7', 'NC')],
                            right=[('14', 'OUT0'), ('13', 'OUT0'), ('12', 'OUT0'), ('11', 'NC'), ('10', 'OUT1'),
                                   ('9', 'OUT1'), ('8', 'OUT1')],
                            top=[('15', 'VS(EP)')], bottom=[('1', 'GND')]),
    '74AHCT1G125': box_sym('74AHCT1G125', 'U', 12.7, 7.62, left=[('2', 'A'), ('1', '~{OE}')], right=[('4', 'Y')],
                           top=[('5', 'VCC')], bottom=[('3', 'GND')]),
    'ESD2_SOT23': box_sym('ESD2_SOT23', 'D', 10.16, 7.62, left=[('1', 'IO1'), ('2', 'IO2')], bottom=[('3', 'GND')]),
    'WIRE_PADS_3': box_sym('WIRE_PADS_3', 'J', 7.62, 10.16, right=[('1', '1'), ('2', '2'), ('3', '3')]),
    'CONN_1x07': box_sym('CONN_1x07', 'J', 7.62, 20.32, right=[(str(i), str(i)) for i in range(1, 8)]),
}

# STM32U599VJT6 (LQFP-100) pad -> pin name, from ST's STM32_open_pin_data (STM32U599VJTx.xml). PB11 is not bonded.
LQFP100 = dict(enumerate((
    'PE2 PE3 PE4 PE5 PE6 VBAT PC13 PC14 PC15 VSS VDD PH0 PH1 NRST PC0 PC1 PC2 PC3 VSSA VREF- VREF+ VDDA PA0 PA1 PA2 '
    'PA3 VSS VDD PA4 PA5 PA6 PA7 PC4 PC5 PB0 PB1 PB2 PE7 PE8 PE9 PE10 PE11 PE12 PE13 PE14 PE15 PB10 VCAP VSS VDD '
    'PB12 PB13 PB14 PB15 PD8 PD9 PD10 PD11 PD12 PD13 PD14 PD15 PC6 PC7 PC8 PC9 PA8 PA9 PA10 PA11 PA12 PA13 VDDUSB '
    'VSS VDD PA14 PA15 PC10 PC11 PC12 PD0 PD1 PD2 PD3 PD4 PD5 PD6 PD7 PB3 PB4 PB5 PB6 PB7 PH3-BOOT0 PB8 PB9 PE0 PE1 '
    'VSS VDD').split(), start=1))


def _mcu_sym():
    by = {}
    for num, n in LQFP100.items():
        by.setdefault(n, []).append((str(num), n))
    port = lambda p: [e for i in range(16) for e in by.get(f'P{p}{i}', [])]
    # +3V3 pins first (stubs go up), then labelled system pins, then GND pins (stubs go down) and a gap.
    left = (by['VDD'] + by['VBAT'] + by['VDDUSB'] + by['VDDA'] + by['VREF+'] + by['VCAP'] + by['NRST'] + by['PH0']
            + by['PH1'] + by['PH3-BOOT0'] + by['VSS'] + by['VSSA'] + by['VREF-'] + [None] + port('A') + port('B'))
    right = port('C') + port('D') + port('E')
    assert len({e[0] for e in left + right if e}) == 100
    return box_sym('STM32U599VJT6', 'U', 35.56, 137.16, left=left, right=right)


LIB['STM32U599VJT6'] = _mcu_sym()

# Display panel FPC pins (DLC-T2.8CHR#1, panel pin -> signal). The FH12 connector sees them in reverse order:
# FPC folded inward through the board slot, so panel pin n = connector pin 41 - n (display_DLC-T2.8CHR1.md).
PANEL = dict(enumerate((['LEDK', 'LEDA', 'GND', 'VDD'] + [f'R{i}' for i in range(8)] + [f'G{i}' for i in range(8)]
                        + [f'B{i}' for i in range(8)]
                        + ['GND', 'PCLK', 'DISP', 'HS', 'VS', 'DE', 'NC', 'GND', 'SCL', 'CS', 'SDA', 'RESET']), start=1))
assert len(PANEL) == 40
LIB['FH12-40S'] = box_sym('FH12-40S', 'J', 20.32, 104.14,
                          left=[(str(k), f'{PANEL[41 - k]}/p{41 - k}') for k in range(1, 41)],
                          bottom=[('MP', 'MP')])
LIB['TPS61169'] = box_sym('TPS61169', 'U', 12.7, 10.16, left=[('5', 'VIN'), ('4', 'CTRL')],
                          right=[('1', 'SW'), ('3', 'FB')], bottom=[('2', 'GND')])
PWR = {n: power_sym(n) for n in ('GND', '+5V', '+3V3', 'PWR_FLAG')}


def keep_edited_symbols():
    """A symbol already embedded in one of the project's sheets wins over the generated one: it may have been edited
    in KiCad (e.g. LMR16030 widened, AP7361C redrawn), and new sheets must reuse that version."""
    if not os.path.isdir(OUT):
        return
    for f in sorted(os.listdir(OUT)):
        if not f.endswith('.kicad_sch'):
            continue
        t = open(os.path.join(OUT, f), encoding='utf-8').read().replace('\r\n', '\n')
        for d, prefix in ((LIB, 'gauge:'), (PWR, 'power:')):
            for n in d:
                s = sx.find_symbol_def(t, prefix + n)
                if s:
                    d[n] = s


keep_edited_symbols()


def may_write(path):
    """Never overwrite a file that already exists (it may have been edited in KiCad) unless --force is given."""
    if FORCE or not os.path.exists(path):
        return True
    print('kept (exists, not overwritten):', os.path.basename(path))
    return False


def lib_pins(lib):
    s = LIB[lib] if lib in LIB else PWR[lib]
    return sx.pins(s)


# ---------------------------------------------------------------------------------------------- sheet builder
class Sheet:
    def __init__(self, fname, title, sheet_no, sheet_uuid):
        self.fname, self.title, self.no, self.uuid = fname, title, sheet_no, sheet_uuid
        self.items, self.used, self.pwr_n = [], set(), 0
        self.pwr_pts = {}  # points used by power-symbol wires -> net
        self.nets = {}  # (ref, pin) -> net, for self-check

    def path(self):
        return f'/{ROOT_UUID}/{self.uuid}'

    def _sym_instance(self, lib_id, ref, value, x, y, props, pin_nums, rot=0, hide_ref=False):
        uid = U(self.fname, ref)
        def prop(k, v, dx, dy, hide, size=1.27):
            return f'''
		(property "{k}" "{v}"
			(at {x+dx:g} {y+dy:g} 0)
			(show_name no)
			(do_not_autoplace no){chr(10)+chr(9)*3+'(hide yes)' if hide else ''}
			(effects
				(font
					(size {size} {size})
				)
			)
		)'''
        p = prop('Reference', ref, 0, -props.get('_ref_dy', 2.54), hide_ref, 1)
        p += prop('Value', value, 0, props.get('_val_dy', 2.54), False, 1)
        for k in ('Footprint', 'Datasheet', 'Description', 'MPN'):
            p += prop(k, props.get(k, ''), 0, 0, True)
        pins = ''.join(f'''
		(pin "{n}"
			(uuid "{U(self.fname, ref, 'pin', n)}")
		)''' for n in pin_nums)
        self.items.append(f'''	(symbol
		(lib_id "{lib_id}")
		(at {x:g} {y:g} {rot})
		(unit 1)
		(body_style 1)
		(exclude_from_sim no)
		(in_bom {'no' if ref.startswith('#') else 'yes'})
		(on_board {'no' if ref.startswith('#') else 'yes'})
		(in_pos_files yes)
		(dnp no)
		(uuid "{uid}"){p}{pins}
		(instances
			(project "{PROJECT}"
				(path "{self.path()}"
					(reference "{ref}")
					(unit 1)
				)
			)
		)
	)''')

    def wire(self, x1, y1, x2, y2):
        self.items.append(f'''	(wire
		(pts
			(xy {x1:g} {y1:g}) (xy {x2:g} {y2:g})
		)
		(stroke
			(width 0)
			(type default)
		)
		(uuid "{U(self.fname, 'w', x1, y1, x2, y2)}")
	)''')

    def label(self, net, x, y, d, glob=False):
        ang = {(1, 0): 0, (-1, 0): 180, (0, -1): 90, (0, 1): 270}[d]
        just = {0: 'left', 180: 'right', 90: 'left', 270: 'right'}[ang]
        if glob:
            self.items.append(f'''	(global_label "{net}"
		(shape passive)
		(at {x:g} {y:g} {ang})
		(fields_autoplaced yes)
		(effects
			(font
				(size 1.27 1.27)
			)
			(justify {just})
		)
		(uuid "{U(self.fname, 'gl', net, x, y)}")
		(property "Intersheetrefs" "${{INTERSHEET_REFS}}"
			(at {x:g} {y:g} 0)
			(hide yes)
			(show_name no)
			(do_not_autoplace no)
			(effects
				(font
					(size 1.27 1.27)
				)
			)
		)
	)''')
        else:
            self.items.append(f'''	(label "{net}"
		(at {x:g} {y:g} {ang})
		(effects
			(font
				(size 1.27 1.27)
			)
			(justify {just} bottom)
		)
		(uuid "{U(self.fname, 'l', net, x, y)}")
	)''')

    def power(self, name, x, y):
        self.pwr_n += 1
        ref = f'#PWR{self.no:02d}{self.pwr_n:02d}' if name != 'PWR_FLAG' else f'#FLG{self.no:02d}{self.pwr_n:02d}'
        self.used.add(name)
        self._sym_instance('power:' + name, ref, name, x, y, {'_ref_dy': -5, '_val_dy': -3.5 if name != 'GND' else 5},
                           ['1'], hide_ref=True)

    def text(self, s, x, y, size=1.27):
        s = s.replace('"', "'").replace(chr(10), chr(92) + 'n')
        self.items.append(f'''	(text "{s}"
		(exclude_from_sim no)
		(at {x:g} {y:g} 0)
		(effects
			(font
				(size {size} {size})
			)
			(justify left top)
		)
		(uuid "{U(self.fname, 'txt', x, y)}")
	)''')

    def part(self, lib, ref, value, x, y, nets, props, globs=()):
        """Place a symbol (no rotation) and connect each pin (by number) to a net via a stub."""
        x, y = snap(x), snap(y)
        self.used.add(lib)
        pins = lib_pins(lib)
        seen = set()
        ends = {}  # stub end -> net, so a power-symbol wire never lands on a neighbouring pin's stub
        for p in pins:
            d = {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}[p['ang']]
            ends[(round(x + p['x'] + d[0] * 2.54, 2), round(y - p['y'] + d[1] * 2.54, 2))] = nets.get(p['num'])
        for p in pins:
            if p['num'] not in nets:
                raise SystemExit(f'{ref}: pin {p["num"]} ({p["name"]}) has no net')
            net = nets[p['num']]
            self.nets[(ref, p['num'])] = net
            px, py = round(x + p['x'], 2), round(y - p['y'], 2)
            if (px, py) in seen:
                continue
            seen.add((px, py))
            d = {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}[p['ang']]
            ex, ey = round(px + d[0] * 2.54, 2), round(py + d[1] * 2.54, 2)
            if net is None:
                self.items.append(f'''	(no_connect
		(at {px:g} {py:g})
		(uuid "{U(self.fname, 'nc', ref, p['num'])}")
	)''')
                continue
            self.wire(px, py, ex, ey)
            if net in ('GND', '+5V', '+3V3'):
                vy = 2.54 if net == 'GND' else -2.54
                if d[1] == 0:
                    # Step outward until the power wire's far end lands neither on a neighbour's stub (other net) nor
                    # on a point another power wire of a different net already uses (two neighbours stepping out).
                    nx = ex
                    while (ends.get((nx, round(ey + vy, 2)), net) != net
                           or self.pwr_pts.get((nx, round(ey + vy, 2)), net) != net
                           or self.pwr_pts.get((nx, ey), net) != net):
                        nx = round(nx + d[0] * 2.54, 2)
                    if nx != ex:
                        self.wire(ex, ey, nx, ey)
                        ex = nx
                    self.pwr_pts[(ex, ey)] = net
                    self.pwr_pts[(ex, round(ey + vy, 2))] = net
                    self.wire(ex, ey, ex, ey + vy)
                    self.power(net, ex, ey + vy)
                elif (d[1] > 0) == (net == 'GND'):
                    self.power(net, ex, ey)
                else:  # stub points the wrong way for the symbol: dog-leg sideways
                    self.wire(ex, ey, ex + 2.54, ey)
                    self.wire(ex + 2.54, ey, ex + 2.54, ey + vy)
                    self.power(net, ex + 2.54, ey + vy)
            else:
                self.label(net, ex, ey, d, glob=net in globs)
        if lib not in ('R', 'C', 'CP', 'L', 'F', 'D_TVS_Bi', 'DS', 'TP'):
            ys = [abs(p['y']) for p in pins] or [0]
            props = dict(props, _ref_dy=max(ys) + 2.54, _val_dy=max(ys) + 2.54)
        self._sym_instance('gauge:' + lib, ref, value, x, y, props, sorted({p['num'] for p in pins}, key=lambda s: (not s.isdigit(), int(s) if s.isdigit() else s)))

    def flag(self, net, x, y, glob=False):
        """PWR_FLAG on a net: flag pin -> short wire -> label/power symbol."""
        x, y = snap(x), snap(y)
        self.used.add('PWR_FLAG')
        self.power('PWR_FLAG', x, y)
        self.wire(x, y, x, y + 2.54)
        if net in ('GND',):
            self.power('GND', x, y + 2.54)
        elif net in ('+5V', '+3V3'):
            self.wire(x, y + 2.54, x + 5.08, y + 2.54)
            self.wire(x + 5.08, y + 2.54, x + 5.08, y + 5.08)
            self.wire(x + 5.08, y + 5.08, x + 7.62, y + 5.08)
            self.wire(x + 7.62, y + 5.08, x + 7.62, y + 2.54)
            self.power(net, x + 7.62, y + 2.54)
        else:
            self.label(net, x, y + 2.54, (1, 0), glob)

    def write(self):
        libs = [LIB[n] for n in sorted(self.used) if n in LIB] + [PWR[n] for n in sorted(self.used) if n in PWR]
        body = '\n'.join(self.items)
        lib_txt = '\n\t\t'.join(libs)
        out = f'''(kicad_sch
	(version 20260306)
	(generator "eeschema")
	(generator_version "10.0")
	(uuid "{self.uuid}")
	(paper "A3")
	(title_block
		(title "CB750K Gauge board - {self.title}")
		(date "{DATE}")
		(rev "A")
		(company "1982 CB750K cafe racer - custom gauge system")
		(comment 1 "Draft for review")
		(comment 2 "Sheet {self.no}")
	)
	(lib_symbols
		{lib_txt}
	)
{body}
	(embedded_fonts no)
)
'''
        if may_write(os.path.join(OUT, self.fname)):
            open(os.path.join(OUT, self.fname), 'w', encoding='utf-8', newline='\n').write(out)
        return self.nets


# ---------------------------------------------------------------------------------------------- footprints
FP = dict(
    R0603='Resistor_SMD:R_0603_1608Metric', C0603='Capacitor_SMD:C_0603_1608Metric',
    C0805='Capacitor_SMD:C_0805_2012Metric', C1206='Capacitor_SMD:C_1206_3216Metric',
    C1210='Capacitor_SMD:C_1210_3225Metric', CP8x10='Capacitor_SMD:CP_Elec_8x10',
    SMB='Diode_SMD:D_SMB', SMA='Diode_SMD:D_SMA', SOT236='Package_TO_SOT_SMD:SOT-23-6',
    LFPAK56='Package_TO_SOT_SMD:LFPAK56', SOT223='Package_TO_SOT_SMD:SOT-223-3_TabPin2',
    DDA='Package_SO:HSOP-8-1EP_3.9x4.9mm_P1.27mm_EP2.41x3.1mm_ThermalVias',
    XAL6060='Inductor_SMD:L_Coilcraft_XAL6060-XXX', F1812='Fuse:Fuse_1812_4532Metric',
    TP='TestPoint:TestPoint_Pad_D1.5mm', J2='custom:SolderWire_1x04_P4.0mm_D1.2mm_TieSlots',
    LQFP100='Package_QFP:LQFP-100_14x14mm_P0.5mm', SOIC8W='Package_SO:SOIC-8_5.3x5.3mm_P1.27mm',
    X3225='Crystal:Crystal_SMD_3225-4Pin_3.2x2.5mm', TC2030='Connector:Tag-Connect_TC2030-IDC-FP_2x03_P1.27mm_Vertical',
    LED0603='LED_SMD:LED_0603_1608Metric', L0603='Inductor_SMD:L_0603_1608Metric',
    FH12='Connector_FFC-FPC:Hirose_FH12-40S-0.5SH_1x40-1MP_P0.50mm_Horizontal',
    SC70_5='Package_TO_SOT_SMD:SOT-353_SC-70-5', LPS4018='Inductor_SMD:L_Coilcraft_LPS4018',
    SOD123F='Diode_SMD:D_SOD-123F', R0805='Resistor_SMD:R_0805_2012Metric',
    SOIC8='Package_SO:SOIC-8_3.9x4.9mm_P1.27mm', SOT23='Package_TO_SOT_SMD:SOT-23',
    TSDSO14='Package_SO:Infineon_PG-TSDSO-14-22', SOT235='Package_TO_SOT_SMD:SOT-23-5',
    W3='custom:SolderWire_1x03_P4.0mm_D1.2mm',
    SKT1x07='Connector_PinSocket_2.00mm:PinSocket_1x07_P2.00mm_Vertical',
)


def fp(k, mpn='', desc=''):
    return {'Footprint': FP[k], 'MPN': mpn, 'Description': desc}


# ---------------------------------------------------------------------------------------------- power sheet
def power_sheet():
    s = Sheet('power.kicad_sch', 'Power input, protection & regulation', 2, U('sheet', 'power'))
    G = {'VIN_RP', 'VIN_SENSE', '+5V_LED', 'CANH', 'CANL', 'PG_5V'}
    R, C = 'R', 'C'

    # Input: J2 pigtail, TVS, ideal diode
    x0, y0 = 40, 50
    s.text('J2: 4-wire pigtail from the brain (fused 3 A at the brain, F3). Pad order matches brain J2.', x0 - 20, y0 - 22)
    s.part('WIRE_PADS_4', 'J2', 'Brain pigtail 4x 20AWG', x0, y0,
           {'1': 'GAUGE_12V', '2': 'GND', '3': 'CANH', '4': 'CANL'},
           fp('J2', '(wire, soldered)'), globs=G)
    s.part('D_TVS_Bi', 'D1', 'SMBJ24CA', x0, y0 + 20, {'1': 'GAUGE_12V', '2': 'GND'},
           fp('SMB', 'SMBJ24CA', '600 W bidirectional TVS, 24 V standoff, ~39 V clamp'))
    s.part(C, 'C1', '100nF 50V X7R', x0, y0 + 32, {'1': 'GAUGE_12V', '2': 'GND'}, fp('C0603'))
    s.text('Bidirectional TVS + 60 V FET (TI LM74700 app note 10.1.1.3): a negative surge clamps at about -39 V, so the\n'
           'FET sees at most 39 + 16 = 55 V. Reverse battery (-12 V) is below the TVS standoff: nothing conducts, nothing blows.',
           x0 - 20, y0 + 42)

    x1 = 110
    s.part('LM74700-Q1', 'U1', 'LM74700QDBVRQ1', x1, y0,
           {'1': 'RP_VCAP', '2': 'GND', '3': 'GAUGE_12V', '4': 'VIN_RP', '5': 'RP_GATE', '6': 'GAUGE_12V'},
           fp('SOT236', 'LM74700QDBVRQ1', 'Ideal-diode controller'), globs=G)
    s.part(C, 'C2', '100nF 50V X7R', x1, y0 + 14, {'1': 'RP_VCAP', '2': 'GAUGE_12V'}, fp('C0603', '', 'VCAP to ANODE'))
    s.part('NMOS_LFPAK56', 'Q1', 'BUK9Y22-60EL', x1 + 40, y0,
           {'1': 'GAUGE_12V', '2': 'GAUGE_12V', '3': 'GAUGE_12V', '4': 'RP_GATE', '5': 'VIN_RP'},
           fp('LFPAK56', 'BUK9Y22-60EL', '60 V logic-level N-FET, source = input, drain = output'), globs=G)
    s.part(C, 'C3', '10uF 50V X7R', x1, y0 + 26, {'1': 'VIN_RP', '2': 'GND'}, fp('C1210', 'CL32B106KBJNNNE'), globs=G)
    s.part(C, 'C4', '100nF 50V X7R', x1, y0 + 36, {'1': 'VIN_RP', '2': 'GND'}, fp('C0603'), globs=G)
    s.text('VIN_RP also feeds the bar-end drivers (BTS7200, io sheet), ahead of the buck filter.', x1 - 10, y0 + 54)

    # Pi filter + VIN sense
    x2 = 200
    s.part('L', 'L1', '4.7uH', x2, y0, {'1': 'VIN_RP', '2': 'VIN_FILT'},
           fp('XAL6060', 'XAL6060-472MEC', 'Input pi filter'), globs=G)
    s.part('CP', 'C5', '100uF 50V', x2, y0 + 12, {'1': 'VIN_FILT', '2': 'GND'},
           fp('CP8x10', 'EEE-FK1H101P', 'Bulk + damping for the pi filter'))
    s.part(C, 'C6', '10uF 50V X7R', x2, y0 + 22, {'1': 'VIN_FILT', '2': 'GND'}, fp('C1210', 'CL32B106KBJNNNE'))
    s.part(C, 'C7', '10uF 50V X7R', x2, y0 + 32, {'1': 'VIN_FILT', '2': 'GND'}, fp('C1210', 'CL32B106KBJNNNE'))
    s.part(C, 'C8', '100nF 50V X7R', x2, y0 + 42, {'1': 'VIN_FILT', '2': 'GND'}, fp('C0603', '', 'At U2 VIN pin'))

    s.part(R, 'R5', '100k 1%', x2, y0 + 62, {'1': 'VIN_RP', '2': 'VIN_SENSE'}, fp('R0603'), globs=G)
    s.part(R, 'R6', '22k 1%', x2, y0 + 72, {'1': 'VIN_SENSE', '2': 'GND'}, fp('R0603'), globs=G)
    s.part(C, 'C18', '100nF', x2, y0 + 82, {'1': 'VIN_SENSE', '2': 'GND'}, fp('C0603'), globs=G)
    s.text('VIN_SENSE = VIN_RP x 22/122 (as on the brain): 14.4 V reads 2.60 V; full scale ~18.3 V.', x2 + 20, y0 + 66)

    # 5 V buck
    x3, y3 = 80, 150
    s.text('5 V buck: LMR16030 (60 V, 3 A, internal compensation), values from the TI datasheet design example\n'
           '(5 V / 3 A / 500 kHz). Loads: LED chain <= 1 A (firmware cap), backlight boost ~0.35 A, 3.3 V rail ~0.3 A.',
           x3 - 40, y3 - 30)
    s.part('LMR16030', 'U2', 'LMR16030PDDAR', x3, y3,
           {'2': 'VIN_FILT', '3': 'VIN_FILT', '4': 'BUCK_RT', '5': 'BUCK_FB', '1': 'BUCK_BOOT', '8': 'BUCK_SW',
            '6': 'PG_5V', '7': 'GND', '9': 'GND'},
           fp('DDA', 'LMR16030PDDAR', '60 V 3 A buck, PGOOD version'), globs=G)
    s.part(R, 'R1', '49.9k 1%', x3 - 40, y3 + 14, {'1': 'BUCK_RT', '2': 'GND'}, fp('R0603', '', 'fSW = 500 kHz'))
    s.part(R, 'R2', '100k 1%', x3 - 40, y3 + 28, {'1': '+5V', '2': 'BUCK_FB'}, fp('R0603', '', 'RFBT'))
    s.part(R, 'R3', '17.8k 1%', x3 - 40, y3 + 42, {'1': 'BUCK_FB', '2': 'GND'}, fp('R0603', '', 'RFBB: 0.75 x (1 + 100/17.8) = 4.96 V'))
    s.part(C, 'C9', '100nF 50V X7R', x3 + 40, y3 - 12, {'1': 'BUCK_BOOT', '2': 'BUCK_SW'}, fp('C0603', '', 'CBOOT'))
    s.part('DS', 'D2', 'B360A-13-F', x3 + 40, y3 + 14, {'1': 'BUCK_SW', '2': 'GND'},
           fp('SMA', 'B360A-13-F', '60 V 3 A Schottky catch diode'))
    s.part('L', 'L2', '10uH', x3 + 80, y3, {'1': 'BUCK_SW', '2': '+5V'},
           fp('XAL6060', 'XAL6060-103MEC', '10 uH, Isat 7.6 A (> 5.7 A max current limit), Irms 5 A'))
    for i, ref in enumerate(('C10', 'C11', 'C12')):
        s.part(C, ref, '47uF 10V X5R', x3 + 80, y3 + 12 + 10 * i, {'1': '+5V', '2': 'GND'}, fp('C1210', 'GRM32ER61A476KE20L'))
    s.part(C, 'C13', '100nF', x3 + 80, y3 + 42, {'1': '+5V', '2': 'GND'}, fp('C0603'))
    s.part(R, 'R4', '100k', x3 + 40, y3 + 30, {'1': '+5V', '2': 'PG_5V'}, fp('R0603', '', 'PGOOD pull-up (PGOOD max 7 V)'), globs=G)

    # 3.3 V LDO, LED supply, test points
    x4, y4 = 270, 165
    s.text('3.3 V: LDO from 5 V. ~0.3 A max -> 0.5 W in SOT-223 (theta-JA ~60 C/W with a copper pour).', x4 - 20, y4 - 22)
    s.part('AP7361C', 'U3', 'AP7361C-33E-13', x4, y4, {'1': '+5V', '3': '+3V3', '2': 'GND'},
           fp('SOT223', 'AP7361C-33E-13', '1 A LDO, SOT-223 (pin 1 IN, 2 GND/tab, 3 OUT)'))
    s.part(C, 'C14', '4.7uF 16V X7R', x4 - 30, y4 + 12, {'1': 'GND', '2': '+5V'}, fp('C0805'))
    s.part(C, 'C15', '10uF 10V X7R', x4 + 30, y4 + 12, {'1': '+3V3', '2': 'GND'}, fp('C0805'))
    s.part(C, 'C16', '100nF', x4 + 30, y4 + 22, {'1': '+3V3', '2': 'GND'}, fp('C0603'))

    s.text('+5V_LED: ring-board LED chain (<= 1 A, firmware cap). The PTC keeps a ring-board short off the main 5 V rail.',
           x4 - 20, y4 + 34)
    s.part('F', 'F1', '1.5A hold PTC', x4, y4 + 46, {'1': '+5V', '2': '+5V_LED'},
           fp('F1812', 'MF-MSMF150-2', 'PTC 1.5 A hold'), globs=G)
    s.part(C, 'C17', '10uF 10V X7R', x4, y4 + 56, {'1': '+5V_LED', '2': 'GND'}, fp('C0805'), globs=G)

    tps = [('TP1', 'VIN_RP'), ('TP2', '+5V'), ('TP3', '+3V3'), ('TP4', 'GND'), ('TP5', 'PG_5V')]
    for i, (ref, net) in enumerate(tps):
        s.part('TP', ref, net, 350, 60 + 12 * i, {'1': net}, fp('TP'), globs=G)

    # PWR_FLAGs: nets fed only through passive pins
    for i, net in enumerate(('GAUGE_12V', 'GND', '+5V', '+3V3', 'VIN_RP', 'VIN_FILT', '+5V_LED')):
        s.flag(net, 300 + 22 * (i % 4), 235 + 16 * (i // 4), glob=net in G)
    return s


# ---------------------------------------------------------------------------------------------- MCU + flash sheet
# Pin map (README "MCU pin map", decided 2026-12-09). Pins not listed are spare (no-connect).
MCU_NETS = {
    # LTDC, 24-bit RGB to the display
    'PE2': 'LTDC_R0', 'PE3': 'LTDC_R1', 'PE15': 'LTDC_R2', 'PD8': 'LTDC_R3', 'PD9': 'LTDC_R4', 'PD10': 'LTDC_R5',
    'PD11': 'LTDC_R6', 'PD12': 'LTDC_R7',
    'PE5': 'LTDC_G0', 'PE6': 'LTDC_G1', 'PE9': 'LTDC_G2', 'PE10': 'LTDC_G3', 'PE11': 'LTDC_G4', 'PE12': 'LTDC_G5',
    'PE13': 'LTDC_G6', 'PE14': 'LTDC_G7',
    'PE4': 'LTDC_B0', 'PB2': 'LTDC_B1', 'PD14': 'LTDC_B2', 'PD15': 'LTDC_B3', 'PD0': 'LTDC_B4', 'PD1': 'LTDC_B5',
    'PE7': 'LTDC_B6', 'PE8': 'LTDC_B7',
    'PD3': 'LTDC_CLK', 'PE0': 'LTDC_HSYNC', 'PE1': 'LTDC_VSYNC', 'PD6': 'LTDC_DE',
    # Quad-SPI graphics flash, OCTOSPI1 port 1
    'PB1': 'QSPI_IO0', 'PB0': 'QSPI_IO1', 'PA7': 'QSPI_IO2', 'PA6': 'QSPI_IO3', 'PB10': 'QSPI_CLK', 'PA4': 'QSPI_NCS',
    # ST7701S set-up (SPI2, 3-wire 9-bit), reset, DISP
    'PB12': 'DISP_CS', 'PB13': 'DISP_SCL', 'PB15': 'DISP_SDA', 'PB14': 'DISP_RESET', 'PD4': 'DISP_EN',
    # CAN
    'PA11': 'CAN_RX', 'PA12': 'CAN_TX', 'PA10': 'CAN_STBY',
    # Bar-end BTS7200s: IN pins on TIM2 CH1-4 (PWM dimming possible), IS on ADC1
    'PA0': 'BAR_L_RUN', 'PA1': 'BAR_L_TURN', 'PA2': 'BAR_R_RUN', 'PA3': 'BAR_R_TURN',
    'PA5': 'BAR_L_DEN', 'PC4': 'BAR_R_DEN', 'PC5': 'BAR_DSEL', 'PC2': 'BAR_L_IS', 'PC3': 'BAR_R_IS',
    # Other analog (ADC1)
    'PC0': 'VIN_SENSE', 'PC1': 'BTN_ADC',
    # Ring board: LED data (SPI1/3 MOSI or TIM3_CH2), chain return, I2C1 for the VEML7700
    'PB5': 'LED_DATA_3V3', 'PC7': 'LED_DOUT_RET', 'PB6': 'I2C_SCL', 'PB7': 'I2C_SDA',
    # Backlight dimming (TIM8_CH1 / TIM3_CH1)
    'PC6': 'BL_PWM',
    # Debug, status, system
    'PA9': 'UART_TX', 'PC8': 'STATUS_LED', 'PA13': 'SWDIO', 'PA14': 'SWCLK', 'PB3': 'SWO',
    'NRST': 'NRST', 'PH0': 'HSE_IN', 'PH1': 'HSE_OUT', 'PH3-BOOT0': 'BOOT0',
    'VDD': '+3V3', 'VBAT': '+3V3', 'VDDUSB': '+3V3', 'VDDA': 'VDDA', 'VREF+': 'VDDA', 'VCAP': 'VCAP',
    'VSS': 'GND', 'VSSA': 'GND', 'VREF-': 'GND',
}


def mcu_sheet():
    s = Sheet('mcu.kicad_sch', 'MCU & graphics flash', 3, U('sheet', 'mcu'))
    G = {n for n in MCU_NETS.values() if n.startswith(('LTDC_', 'DISP_', 'CAN_', 'BAR_', 'LED_', 'I2C_'))}
    G |= {'VIN_SENSE', 'BTN_ADC', 'BL_PWM'}
    R, C = 'R', 'C'

    xm, ym = 200, 150
    s.part('STM32U599VJT6', 'U4', 'STM32U599VJT6', xm, ym, {str(num): MCU_NETS.get(n) for num, n in LQFP100.items()},
           fp('LQFP100', 'STM32U599VJT6', 'Cortex-M33 160 MHz, 4 MB flash, LTDC, FDCAN; internal LDO variant'), globs=G)
    s.text('U4 STM32U599VJT6 (LDO variant). Pin map: README.md "MCU pin map". Spare pins are no-connect:\n'
           'PA8 PA15 PB4 PB8 PB9 PC9-PC15 PD2 PD5 PD7 PD13. SWO (PB3) goes to the Tag-Connect pin 6.',
           xm - 45, ym - 88)

    # Supply decoupling (ST AN5373 / DS: 100 nF per VDD + bulk; VCAP 4.7 uF total; VBAT tied to VDD + 100 nF;
    # VDDUSB tied to VDD when USB is unused; VDDA filtered from 3V3, VREF+ = VDDA)
    xc, yc = 40, 40
    s.text('Decoupling: one 100 nF at each VDD pin (11, 28, 50, 75, 100) + 10 uF bulk. VBAT and VDDUSB tied to 3V3\n'
           '(no backup cell, USB unused). VCAP: 4.7 uF low-ESR X7R at pin 48 (internal LDO).', xc - 10, yc - 22)
    for i, ref in enumerate(('C19', 'C20', 'C21', 'C22', 'C23')):
        s.part(C, ref, '100nF', xc + 14 * i, yc, {'1': '+3V3', '2': 'GND'}, fp('C0603', '', 'VDD pin decoupling'))
    s.part(C, 'C24', '10uF 10V X7R', xc + 70, yc, {'1': '+3V3', '2': 'GND'}, fp('C0805', '', 'VDD bulk'))
    s.part(C, 'C25', '100nF', xc, yc + 20, {'1': '+3V3', '2': 'GND'}, fp('C0603', '', 'VBAT (pin 6)'))
    s.part(C, 'C26', '100nF', xc + 14, yc + 20, {'1': '+3V3', '2': 'GND'}, fp('C0603', '', 'VDDUSB (pin 73)'))
    s.part(C, 'C27', '4.7uF 10V X7R', xc + 28, yc + 20, {'1': 'VCAP', '2': 'GND'},
           fp('C0805', '', 'VCAP (pin 48), low ESR'))
    s.part('L', 'FB1', 'Ferrite 600R', xc, yc + 42, {'1': '+3V3', '2': 'VDDA'},
           fp('L0603', 'BLM18AG601SN1D', 'VDDA filter'))
    s.part(C, 'C28', '1uF', xc + 20, yc + 42, {'1': 'VDDA', '2': 'GND'}, fp('C0603', '', 'VDDA (pin 22)'))
    s.part(C, 'C29', '100nF', xc + 34, yc + 42, {'1': 'VDDA', '2': 'GND'}, fp('C0603', '', 'VDDA (pin 22)'))
    s.part(C, 'C30', '100nF', xc + 48, yc + 42, {'1': 'VDDA', '2': 'GND'}, fp('C0603', '', 'VREF+ (pin 21)'))

    # HSE 16 MHz
    xh, yh = 40, 110
    s.text('HSE 16 MHz for FDCAN / LTDC accuracy. CL 8 pF: 2 x 10 pF + ~3 pF stray.\n'
           'gm_crit = 4 ESR (2 pi f)^2 (C0 + CL)^2 ~ 0.3 mA/V (ESR 80 R, C0 1.5 pF) << 1.5 mA/V (DS Gmcritmax). No LSE.',
           xh - 10, yh - 14)
    s.part('XTAL_4PIN', 'Y1', '16MHz CL8pF', xh + 20, yh + 6, {'1': 'HSE_IN', '2': 'GND', '3': 'HSE_OUT', '4': 'GND'},
           fp('X3225', 'NX3225GA-16.000M-STD-CRG-2', '16 MHz, CL 8 pF, ESR <= 80 R'))
    s.part(C, 'C31', '10pF C0G', xh, yh + 22, {'1': 'HSE_IN', '2': 'GND'}, fp('C0603'))
    s.part(C, 'C32', '10pF C0G', xh + 40, yh + 22, {'1': 'HSE_OUT', '2': 'GND'}, fp('C0603'))

    # Reset, boot, debug
    xr, yr = 40, 160
    s.part(C, 'C33', '100nF', xr, yr, {'1': 'NRST', '2': 'GND'}, fp('C0603', '', 'NRST'))
    s.part(R, 'R7', '10k', xr + 16, yr, {'1': 'BOOT0', '2': 'GND'}, fp('R0603', '', 'BOOT0 pull-down: boot from flash'))
    s.part('TP', 'TP6', 'BOOT0', xr + 32, yr, {'1': 'BOOT0'}, fp('TP'))
    s.text('J3: Tag-Connect TC2030-IDC footprint (no part), as on the brain. Pin 6 = SWO (PB3).', xr - 10, yr + 14)
    s.part('TC2030_SWD', 'J3', 'TC2030-IDC', xr + 20, yr + 32,
           {'1': '+3V3', '2': 'SWDIO', '3': 'NRST', '4': 'SWCLK', '5': 'GND', '6': 'SWO'},
           fp('TC2030', 'TC2030-IDC (cable, footprint only)'))
    s.part('TP', 'TP7', 'UART_TX', xr + 60, yr + 32, {'1': 'UART_TX'}, fp('TP', '', 'USART1 TX debug log'))
    s.part(R, 'R8', '1k', xr, yr + 62, {'1': 'STATUS_LED', '2': 'STATUS_LED_A'}, fp('R0603'))
    s.part('LED', 'D3', 'Red', xr + 20, yr + 62, {'1': 'GND', '2': 'STATUS_LED_A'},
           fp('LED0603', 'LTST-C191KRKT', 'Status LED, active high'))

    # Graphics flash
    xf, yf = 320, 50
    s.text('U5 W25Q128JVSIQ, quad SPI on OCTOSPI1 port 1. The -IQ part ships with QE = 1, so /WP = IO2 and\n'
           '/HOLD = IO3 work in quad mode with no pull-ups. NCS pulled up so the flash stays deselected during reset.',
           xf - 30, yf - 22)
    s.part('SPI_MEM_SOIC8', 'U5', 'W25Q128JVSIQ', xf, yf,
           {'1': 'QSPI_NCS', '2': 'QSPI_IO1', '3': 'QSPI_IO2', '4': 'GND', '5': 'QSPI_IO0', '6': 'QSPI_CLK',
            '7': 'QSPI_IO3', '8': '+3V3'},
           fp('SOIC8W', 'W25Q128JVSIQ', '16 MB quad-SPI NOR: graphics and fonts'))
    s.part(R, 'R11', '10k', xf - 30, yf + 24, {'1': '+3V3', '2': 'QSPI_NCS'}, fp('R0603', '', 'NCS pull-up'))
    s.part(C, 'C34', '100nF', xf, yf + 24, {'1': '+3V3', '2': 'GND'}, fp('C0603', '', 'U5 VCC'))

    # I2C pull-ups for the ring-board sensor
    xi, yi = 320, 110
    s.text('I2C1 pull-ups for the VEML7700 on the ring board.', xi - 30, yi - 10)
    s.part(R, 'R9', '4.7k', xi - 20, yi, {'1': '+3V3', '2': 'I2C_SCL'}, fp('R0603'), globs=G)
    s.part(R, 'R10', '4.7k', xi, yi, {'1': '+3V3', '2': 'I2C_SDA'}, fp('R0603'), globs=G)
    return s


# ---------------------------------------------------------------------------------------------- display sheet
def display_sheet():
    s = Sheet('display.kicad_sch', 'Display & backlight', 4, U('sheet', 'display'))
    R, C = 'R', 'C'
    panel_net = {'LEDK': 'BL_LEDK', 'LEDA': 'BL_VOUT', 'GND': 'GND', 'VDD': '+3V3', 'NC': None,
                 'PCLK': 'DISP_PCLK', 'DISP': 'DISP_EN', 'HS': 'LTDC_HSYNC', 'VS': 'LTDC_VSYNC', 'DE': 'LTDC_DE',
                 'SCL': 'DISP_SCL', 'CS': 'DISP_CS', 'SDA': 'DISP_SDA', 'RESET': 'DISP_RESET'}
    panel_net.update({f'{c}{i}': f'LTDC_{c}{i}' for c in 'RGB' for i in range(8)})
    G = {n for n in panel_net.values() if n and n.startswith(('LTDC_', 'DISP_')) and n != 'DISP_PCLK'} | {'BL_PWM', 'LTDC_CLK'}

    xj, yj = 230, 150
    nets = {str(k): panel_net[PANEL[41 - k]] for k in range(1, 41)}
    nets['MP'] = 'GND'
    s.text('J4: Hirose FH12-40S-0.5SH(55), bottom contact. The panel FPC goes rearward through the board slot and\n'
           'folds INWARD onto the rear face, so panel pin n = connector pin 41 - n (pin names show the panel pin as /pN).\n'
           'Re-check this if the fold direction or the connector orientation changes. MP pads to GND.',
           xj - 60, yj - 72)
    s.part('FH12-40S', 'J4', 'FH12-40S-0.5SH(55)', xj, yj, nets,
           fp('FH12', 'FH12-40S-0.5SH(55)', '40-pin 0.5 mm FPC, bottom contact, for DLC-T2.8CHR#1'), globs=G)

    # Panel logic supply and control lines
    xl, yl = 60, 50
    s.text('Panel VDD = 3.3 V (ST7701S VDD 2.5-3.6 V, VDDI <= 3.3 V; confirm with DLC).', xl - 20, yl - 14)
    s.part(C, 'C35', '4.7uF 10V X7R', xl, yl, {'1': 'GND', '2': '+3V3'}, fp('C0805', '', 'Panel VDD, at J4'))
    s.part(C, 'C36', '100nF', xl + 16, yl, {'1': '+3V3', '2': 'GND'}, fp('C0603', '', 'Panel VDD, at J4'))

    s.text('PCLK ~20.5 MHz: series resistor at the MCU pin (U4 PD3) damps ringing on the FPC.', xl - 20, yl + 16)
    s.part(R, 'R12', '22R', xl + 10, yl + 28, {'1': 'LTDC_CLK', '2': 'DISP_PCLK'},
           fp('R0603', '', 'PCLK series termination, place at U4'), globs=G)

    s.text('Defaults while the MCU is in reset: panel held in reset, DISP off, set-up SPI deselected\n'
           '(ST7701S: RESX low >= 10 us; 5 ms before commands; 120 ms before Sleep Out).', xl - 20, yl + 42)
    s.part(R, 'R13', '10k', xl, yl + 60, {'1': 'DISP_RESET', '2': 'GND'}, fp('R0603', '', 'RESET pull-down'), globs=G)
    s.part(R, 'R14', '100k', xl + 16, yl + 60, {'1': 'DISP_EN', '2': 'GND'}, fp('R0603', '', 'DISP pull-down'), globs=G)
    s.part(R, 'R15', '10k', xl + 32, yl + 60, {'1': '+3V3', '2': 'DISP_CS'}, fp('R0603', '', 'CS pull-up'), globs=G)

    # Backlight boost
    xb, yb = 80, 190
    s.text('Backlight: 2 strings x 4 LEDs inside the panel, 120 mA total at ~12 V (LEDA pin 2, LEDK pin 1).\n'
           'TPS61169 boost from 5 V, 1.2 MHz. I_LED = 204 mV / R_SET = 0.204 / 1.69 = 121 mA.\n'
           'BL_PWM 5-100 kHz on CTRL scales the current (analog dimming); CTRL low > 2.5 ms = off.\n'
           'Open LED: OVP clamps SW at 36-39 V, so D4 and C39 are rated > 40 V.\n'
           'L3: I_in ~0.4 A, ripple ~0.26 A -> peak ~0.55 A; start-up limit 0.72 A, I_LIM 1.2-2.4 A.\n'
           'TPS61169 comes only in SC70-5 (0.65 mm pitch).',
           xb - 40, yb - 44)
    s.part('TPS61169', 'U6', 'TPS61169DCKR', xb, yb,
           {'5': '+5V', '4': 'BL_PWM', '1': 'BL_SW', '3': 'BL_LEDK', '2': 'GND'},
           fp('SC70_5', 'TPS61169DCKR', 'WLED boost, 38 V, 1.2 MHz, PWM-to-analog dimming'), globs=G)
    s.part(C, 'C37', '4.7uF 10V X7R', xb - 40, yb + 16, {'1': '+5V', '2': 'GND'}, fp('C0805', '', 'U6 VIN'))
    s.part(C, 'C38', '100nF', xb - 26, yb + 16, {'1': '+5V', '2': 'GND'}, fp('C0603', '', 'U6 VIN'))
    s.part(R, 'R16', '100k', xb - 12, yb + 16, {'1': 'BL_PWM', '2': 'GND'}, fp('R0603', '', 'Backlight off until the MCU drives CTRL'), globs=G)
    s.part('L', 'L3', '10uH', xb + 10, yb - 20, {'1': '+5V', '2': 'BL_SW'},
           fp('LPS4018', 'LPS4018-103MRB', '10 uH shielded, Isat >= 1 A'))
    s.part('DS', 'D4', 'PMEG6010CEH', xb + 40, yb - 8, {'1': 'BL_VOUT', '2': 'BL_SW'},
           fp('SOD123F', 'PMEG6010CEH', '60 V 1 A Schottky'))
    s.part(C, 'C39', '2.2uF 50V X7R', xb + 60, yb + 6, {'1': 'BL_VOUT', '2': 'GND'}, fp('C1206', '', 'Boost output, > 40 V'))
    s.part(R, 'R17', '1.69R 1%', xb + 40, yb + 20, {'1': 'BL_LEDK', '2': 'GND'}, fp('R0805', '', 'R_SET: 120 mA LED current'))
    s.part('TP', 'TP8', 'BL_VOUT', xb + 80, yb + 6, {'1': 'BL_VOUT'}, fp('TP'))
    return s


# ---------------------------------------------------------------------------------------------- CAN sheet
def can_sheet():
    s = Sheet('can.kicad_sch', 'CAN transceiver & termination', 5, U('sheet', 'can'))
    G = {'CAN_TX', 'CAN_RX', 'CAN_STBY', 'CANH', 'CANL'}
    R, C = 'R', 'C'
    x0, y0 = 120, 100
    s.text('Same transceiver circuit as the brain (can.kicad_sch there): MCP2542FD, VDD 5 V, VIO 3.3 V.\n'
           'FDCAN1 drives it directly (U4 PA12 TX, PA11 RX). TXD has an internal pull-up to VIO, so the bus stays\n'
           'recessive while the MCU is in reset. R18 holds STBY low (awake) until PA10 is driven; firmware can\n'
           'set PA10 high for standby.', x0 - 60, y0 - 40)
    s.part('MCP2542FD', 'U7', 'MCP2542FDT-E/SN', x0, y0,
           {'1': 'CAN_TX', '2': 'GND', '3': '+5V', '4': 'CAN_RX', '5': '+3V3', '6': 'CANL', '7': 'CANH', '8': 'CAN_STBY'},
           fp('SOIC8', 'MCP2542FDT-E/SN', 'CAN-FD transceiver, 8 Mbps, VIO 1.8-5.5 V'), globs=G)
    s.part(C, 'C40', '100nF 50V X7R', x0 - 50, y0 + 30, {'1': '+5V', '2': 'GND'}, fp('C0603', '', 'U7 VDD'))
    s.part(C, 'C41', '100nF 50V X7R', x0 - 34, y0 + 30, {'1': '+3V3', '2': 'GND'}, fp('C0603', '', 'U7 VIO'))
    s.part(R, 'R18', '10k', x0 - 18, y0 + 30, {'1': 'CAN_STBY', '2': 'GND'},
           fp('R0603', '', 'STBY pull-down: transceiver awake during MCU reset'), globs=G)

    x1 = 220
    s.text('The gauge is the other end of the bus (the brain terminates its end), so it is terminated here:\n'
           'split termination 2 x 60.4R + 4.7nF to GND, as on the brain. A future ECU joins as a short stub,\n'
           'not as a third terminated end.', x1 - 30, y0 - 40)
    s.part(R, 'R19', '60.4R 1%', x1, y0 - 10, {'1': 'CANH', '2': 'CAN_SPLIT'}, fp('R0805', '', 'Split termination'), globs=G)
    s.part(R, 'R20', '60.4R 1%', x1, y0 + 6, {'1': 'CAN_SPLIT', '2': 'CANL'}, fp('R0805', '', 'Split termination'), globs=G)
    s.part(C, 'C42', '4.7nF 50V', x1 + 20, y0 + 6, {'1': 'CAN_SPLIT', '2': 'GND'}, fp('C0603', '', 'Split termination'))
    s.part('NUP2105L', 'D5', 'NUP2105LT1G', x1, y0 + 30, {'1': 'CANH', '2': 'CANL', '3': 'GND'},
           fp('SOT23', 'NUP2105LT1G', 'CAN bus ESD protection'), globs=G)
    s.part('TP', 'TP9', 'CANH', x1 + 40, y0 - 10, {'1': 'CANH'}, fp('TP'), globs=G)
    s.part('TP', 'TP10', 'CANL', x1 + 40, y0 + 6, {'1': 'CANL'}, fp('TP'), globs=G)
    return s


# ---------------------------------------------------------------------------------------------- IO sheet
def io_sheet():
    s = Sheet('io.kicad_sch', 'IO: bar-ends, buttons, ring board', 6, U('sheet', 'io'))
    G = {'VIN_RP', 'BAR_DSEL', 'BTN_ADC', 'LED_DATA_3V3', 'LED_DOUT_RET', 'I2C_SCL', 'I2C_SDA', '+5V_LED'}
    for side in 'LR':
        G |= {f'BAR_{side}_RUN', f'BAR_{side}_TURN', f'BAR_{side}_DEN', f'BAR_{side}_IS'}
    R, C = 'R', 'C'

    s.text('Bar-ends: one BTS7200-2EPA per side, CH0 = running light, CH1 = turn (LED bar-ends, <= ~0.5 A per channel).\n'
           'VS = VIN_RP (after the ideal diode, ahead of the buck filter). Values from the datasheet (Rev 1.11) table 24:\n'
           '4.7k on IN/DEN/DSEL (uC protection; output turns off on loss of ground), 47R in GND, 10nF per output,\n'
           '100nF on VS. IS: k_ILIS ~665, so 0.5 A -> 0.75 mA. R_SENSE 330R (not 1.2k) keeps the fault current\n'
           '(I_IS(FAULT) 4.4-10 mA) at <= 3.3 V for the ADC: 0.5 A reads 0.25 V, a fault reads 1.45-3.3 V.\n'
           'IN pins are on TIM2 CH1-4, so the running lights can be PWM-dimmed. DSEL is shared (one MCU pin).',
           20, 15)
    for i, side in enumerate('LR'):
        u, xb, yb = ('U8', 'U9')[i], 90 + 170 * i, 90
        p = f'BAR{side}_'
        s.part('BTS7200-2EPA', u, 'BTS7200-2EPA', xb, yb,
               {'2': p + 'IN0', '6': p + 'IN1', '3': p + 'DEN', '5': p + 'DSEL', '4': p + 'IS', '7': None,
                '14': p + 'RUN', '13': p + 'RUN', '12': p + 'RUN', '11': None,
                '10': p + 'TURN', '9': p + 'TURN', '8': p + 'TURN', '15': 'VIN_RP', '1': p + 'GND'},
               fp('TSDSO14', 'BTS7200-2EPAXUMA1', f'Bar-end {"left" if side == "L" else "right"}: 2 x 200 mOhm high-side switch'),
               globs=G)
        refs = iter(range(21 + 8 * i, 29 + 8 * i))
        r = lambda: f'R{next(refs)}'
        crefs = iter(range(43 + 5 * i, 48 + 5 * i))
        c = lambda: f'C{next(crefs)}'
        xl = xb - 50
        for k, (mcu, dev) in enumerate(((f'BAR_{side}_RUN', 'IN0'), (f'BAR_{side}_TURN', 'IN1'),
                                        (f'BAR_{side}_DEN', 'DEN'), ('BAR_DSEL', 'DSEL'))):
            s.part(R, r(), '4.7k', xl, yb - 30 + 12 * k, {'1': mcu, '2': p + dev}, fp('R0603', '', f'R{dev}'), globs=G)
        s.part(R, r(), '47R', xb, yb + 34, {'1': p + 'GND', '2': 'GND'}, fp('R0603', '', 'RGND'))
        s.part(R, r(), '4.7k', xl, yb + 22, {'1': p + 'IS', '2': p + 'ISS'}, fp('R0603', '', 'RIS_PROT'))
        s.part(R, r(), '330R 1%', xl - 16, yb + 36, {'1': p + 'ISS', '2': 'GND'}, fp('R0603', '', 'RSENSE'))
        s.part(R, r(), '4.7k', xl, yb + 50, {'1': p + 'ISS', '2': f'BAR_{side}_IS'}, fp('R0603', '', 'RADC'), globs=G)
        s.part(C, c(), '1nF', xl + 16, yb + 62, {'1': f'BAR_{side}_IS', '2': 'GND'}, fp('C0603', '', 'CSENSE (RADC x C = 4.7 us)'), globs=G)
        s.part(C, c(), '100nF 50V X7R', xb + 18, yb - 30, {'1': 'VIN_RP', '2': 'GND'}, fp('C0603', '', 'CVS'), globs=G)
        s.part(C, c(), '10nF 50V X7R', xb + 40, yb + 22, {'1': p + 'RUN', '2': 'GND'}, fp('C0603', '', 'COUT0'))
        s.part(C, c(), '10nF 50V X7R', xb + 54, yb + 22, {'1': p + 'TURN', '2': 'GND'}, fp('C0603', '', 'COUT1'))
        s.part('WIRE_PADS_3', ('J5', 'J6')[i], f'Bar-end {"left" if side == "L" else "right"}', xb + 60, yb - 8,
               {'1': p + 'RUN', '2': p + 'TURN', '3': 'GND'},
               fp('W3', '(wire, soldered)', '3 x 20 AWG: 1 running, 2 turn, 3 GND'))

    # Buttons
    xp, yp = 60, 200
    s.text('Handlebar pod: 2 buttons to GND, 3 wires (A, B, common). Ladder on one ADC pin (BTN_ADC = PC1):\n'
           'none 3.30 V; A 2.27 V (22k); B 1.65 V (10k); A+B 1.34 V (6.9k). Narrowest gap 0.31 V with 1% parts.\n'
           'D6 clamps ESD on the pod wires.', xp - 40, yp - 24)
    s.part(R, 'R37', '10k 1%', xp, yp, {'1': '+3V3', '2': 'BTN_ADC'}, fp('R0603', '', 'Ladder pull-up'), globs=G)
    s.part(R, 'R38', '22k 1%', xp + 20, yp + 14, {'1': 'BTN_ADC', '2': 'BTN_A'}, fp('R0603', '', 'Button A'), globs=G)
    s.part(R, 'R39', '10k 1%', xp + 20, yp + 28, {'1': 'BTN_ADC', '2': 'BTN_B'}, fp('R0603', '', 'Button B'), globs=G)
    s.part(C, 'C53', '100nF', xp, yp + 22, {'1': 'BTN_ADC', '2': 'GND'}, fp('C0603', '', 'ADC filter / debounce'), globs=G)
    s.part('ESD2_SOT23', 'D6', 'PESD5V0S2BT', xp + 50, yp + 40, {'1': 'BTN_A', '2': 'BTN_B', '3': 'GND'},
           fp('SOT23', 'PESD5V0S2BT,215', '2-line bidirectional ESD, 5 V'))
    s.part('WIRE_PADS_3', 'J7', 'Button pod', xp + 70, yp + 14, {'1': 'BTN_A', '2': 'BTN_B', '3': 'GND'},
           fp('W3', '(wire, soldered)', '3 wires: 1 button A, 2 button B, 3 common (GND)'))

    # Ring board link
    xr, yr = 230, 200
    s.text('Ring board link: one board-to-board connector, Samtec 2.0 mm 1x7 (SMM socket here, TMM header on the\n'
           'ring board). Through-hole socket on the main board FRONT face, in the band outside the display, soldered\n'
           'from the rear. One GND pin: no cable, and TMM/SMM contacts carry the 1 A LED current.\n'
           'Exact SMM/TMM part numbers (socket height, pin length) TBD from the board-to-board gap.\n'
           'U10 lifts the 3.3 V LED data to 5 V (WS2812-class inputs need >= 0.7 VDD). The return is divided to 3.2 V.',
           xr - 50, yr - 30)
    s.part('74AHCT1G125', 'U10', '74AHCT1G125GV', xr - 30, yr + 6,
           {'2': 'LED_DATA_3V3', '1': 'GND', '4': 'LED_DATA_BUF', '5': '+5V', '3': 'GND'},
           fp('SOT235', '74AHCT1G125GV,125', '3.3 V -> 5 V LED data buffer (TTL input levels)'), globs=G)
    s.part(C, 'C54', '100nF', xr - 50, yr + 22, {'1': '+5V', '2': 'GND'}, fp('C0603', '', 'U10 VCC'))
    s.part(R, 'R40', '33R', xr, yr + 2, {'1': 'LED_DATA_BUF', '2': 'LED_DATA_5V'}, fp('R0603', '', 'Data line series resistor'))
    s.part(R, 'R41', '10k', xr, yr + 28, {'1': 'LED_DOUT_5V', '2': 'LED_DOUT_RET'}, fp('R0603', '', 'Return divider top'), globs=G)
    s.part(R, 'R42', '18k', xr, yr + 42, {'1': 'LED_DOUT_RET', '2': 'GND'}, fp('R0603', '', 'Return divider: 5 V -> 3.2 V'), globs=G)
    s.part('CONN_1x07', 'J8', 'Ring board', xr + 40, yr + 14,
           {'1': '+5V_LED', '2': 'GND', '3': 'LED_DATA_5V', '4': 'LED_DOUT_5V', '5': '+3V3', '6': 'I2C_SDA', '7': 'I2C_SCL'},
           fp('SKT1x07', 'Samtec SMM-107 (height TBD)',
              '2.0 mm 1x7 socket to ring board: 1 +5V_LED, 2 GND, 3 LED data, 4 DOUT return, 5 3V3, 6 SDA, 7 SCL'),
           globs=G)
    s.part('TP', 'TP11', 'LED_DATA_5V', xr + 10, yr - 8, {'1': 'LED_DATA_5V'}, fp('TP'))
    return s


# ---------------------------------------------------------------------------------------------- root + project
def root_sheet(subs):
    blocks = []
    for i, s in enumerate(subs):
        x, y = 60 + 50 * i, 100
        blocks.append(f'''	(sheet
		(at {x} {y})
		(size 34.29 41.91)
		(exclude_from_sim no)
		(in_bom yes)
		(on_board yes)
		(dnp no)
		(fields_autoplaced yes)
		(stroke
			(width 0.1524)
			(type solid)
		)
		(fill
			(color 0 0 0 0)
		)
		(uuid "{s.uuid}")
		(property "Sheetname" "{s.title}"
			(at {x} {y - 0.7116:g} 0)
			(show_name no)
			(do_not_autoplace no)
			(effects
				(font
					(size 1.27 1.27)
				)
				(justify left bottom)
			)
		)
		(property "Sheetfile" "{s.fname}"
			(at {x} {y + 42.4946:g} 0)
			(show_name no)
			(do_not_autoplace no)
			(effects
				(font
					(size 1.27 1.27)
				)
				(justify left top)
			)
		)
		(instances
			(project "{PROJECT}"
				(path "/{ROOT_UUID}"
					(page "{s.no}")
				)
			)
		)
	)''')
    notes = ('Gauge board Rev A (draft). Decisions and open items: README.md. Brain side: ../brain_revA/HANDOFF.md.\\n'
             'Net names are global between sheets (global labels); all symbol pins are passive, as on the brain.\\n'
             'Sheets still to draw: MCU + flash, display + backlight, CAN, IO (bar-ends, buttons, ring-board link).')
    out = f'''(kicad_sch
	(version 20260306)
	(generator "eeschema")
	(generator_version "10.0")
	(uuid "{ROOT_UUID}")
	(paper "A3")
	(title_block
		(title "CB750K Gauge board - Top level")
		(date "{DATE}")
		(rev "A")
		(company "1982 CB750K cafe racer - custom gauge system")
		(comment 1 "Draft for review")
		(comment 2 "Sheet 1")
	)
	(lib_symbols)
	(text "{notes}"
		(exclude_from_sim no)
		(at 40 40 0)
		(effects
			(font
				(size 2 2)
			)
			(justify left top)
		)
		(uuid "{U('root', 'notes')}")
	)
{chr(10).join(blocks)}
	(sheet_instances
		(path "/"
			(page "1")
		)
	)
	(embedded_fonts no)
)
'''
    path = os.path.join(OUT, PROJECT + '.kicad_sch')
    if may_write(path):
        open(path, 'w', encoding='utf-8', newline='\n').write(out)
    else:
        t = open(path, encoding='utf-8').read()
        for s in subs:
            if f'"{s.fname}"' not in t:
                print(f'  root sheet has no box for {s.fname}: add it by hand in KiCad (Place > Sheet)')


def project_file(subs):
    pro = json.load(open(os.path.join(BRAIN, 'cb750_brain.kicad_pro'), encoding='utf-8'))
    pro['meta']['filename'] = PROJECT + '.kicad_pro'
    sch = pro['schematic']
    sch['top_level_sheets'] = [{'filename': PROJECT + '.kicad_sch', 'name': PROJECT, 'uuid': ROOT_UUID}]
    sch.pop('used_designators', None)
    pro['sheets'] = [[ROOT_UUID, PROJECT]] + [[s.uuid, s.title] for s in subs]
    for k in ('pcbnew',):
        pro.get(k, {}).pop('last_paths', None)
    path = os.path.join(OUT, PROJECT + '.kicad_pro')
    if may_write(path):
        json.dump(pro, open(path, 'w', encoding='utf-8', newline='\n'), indent=2)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    subs = [power_sheet(), mcu_sheet(), display_sheet(), can_sheet(), io_sheet()]
    allnets = {}
    for s in subs:
        allnets.update(s.write())
    root_sheet(subs)
    project_file(subs)
    import shutil
    os.makedirs(os.path.join(OUT, 'custom.pretty'), exist_ok=True)
    fp_file = 'SolderWire_1x04_P4.0mm_D1.2mm_TieSlots.kicad_mod'
    if may_write(os.path.join(OUT, 'custom.pretty', fp_file)):
        shutil.copy(os.path.join(BRAIN, 'custom.pretty', fp_file), os.path.join(OUT, 'custom.pretty'))
    if may_write(os.path.join(OUT, 'fp-lib-table')):
        open(os.path.join(OUT, 'fp-lib-table'), 'w', newline=chr(10)).write(chr(10).join([
            '(fp_lib_table', '  (version 7)',
            '  (lib (name "custom")(type "KiCad")(uri "${KIPRJMOD}/custom.pretty")(options "")(descr "Gauge board custom footprints"))',
            ')', '']))
    if may_write(os.path.join(OUT, PROJECT + '.kicad_dru')):
        shutil.copy(os.path.join(BRAIN, 'cb750_brain.kicad_dru'), os.path.join(OUT, PROJECT + '.kicad_dru'))
    json.dump({f'{r}.{p}': n for (r, p), n in allnets.items()}, open(os.path.join(tempfile.gettempdir(), 'cb750_gauge_intended_nets.json'), 'w'), indent=1)
    print('sheets:', [s.fname for s in subs])
