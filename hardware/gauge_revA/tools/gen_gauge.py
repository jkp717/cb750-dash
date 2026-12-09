"""Generate the gauge Rev A KiCad schematic (draft) -- power sheet first.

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
    """Rectangle symbol, passive pins. left/right lists of (num, name) from top; bottom/top from left. Pin pitch 2.54."""
    pins = []
    def put(lst, side):
        n = len(lst)
        for i, (num, pname) in enumerate(lst):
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
}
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
        self._sym_instance('gauge:' + lib, ref, value, x, y, props, sorted({p['num'] for p in pins}, key=lambda s: int(s)))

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
    s.part(C, 'C14', '4.7uF 16V X7R', x4 - 30, y4 + 12, {'1': '+5V', '2': 'GND'}, fp('C0805'))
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
    subs = [power_sheet()]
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
