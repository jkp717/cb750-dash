"""Pin-assignment check for the gauge MCU (STM32U599, LQFP-100).

Usage:
  curl -LO https://raw.githubusercontent.com/STMicroelectronics/STM32_open_pin_data/master/mcu/STM32U599VJTx.xml
  python pinsolve.py STM32U599VJTx.xml [-v]
(STM32U599VJTxQ.xml for the SMPS variant.) The ST file is not committed.

Edits the requirement list in build(), then finds a pin for every signal by bipartite matching, for each
choice of peripheral instance. Checks routing only, not clocks or I/O speed.
"""
import sys, re, itertools, xml.etree.ElementTree as ET
ns={'m':'http://dummy.com'}
root=ET.parse(sys.argv[1]).getroot()
pins={}
for p in root.findall('m:Pin',ns):
    if p.get('Type')!='I/O': continue
    pins[p.get('Name')]=set(s.get('Name') for s in p.findall('m:Signal',ns))
# reserved fixed pins

fixed={}
for n in list(pins):
    base=n.split('-')[0].split(' ')[0]
    if base in ('PA13','PA14','PH0','PH1'): fixed[n]=base
    if base in ('PC14','PC15'): fixed[n]='LSE (or spare)'
    if base=='PH3': fixed[n]='BOOT0'
free=[n for n in pins if n not in fixed]
sig=lambda s:(lambda n:s in pins[n])
rx=lambda r:(lambda n:any(re.fullmatch(r,x) for x in pins[n]))
anyio=lambda n:True
adc=rx(r'ADC1_IN\d+')
def build(octo_port,i2c,flash,uart):
    req=[]
    for c in 'RGB':
        for i in range(8): req.append((f'LTDC_{c}{i}',sig(f'LTDC_{c}{i}')))
    for s in ('CLK','HSYNC','VSYNC','DE'): req.append(('LTDC_'+s,sig('LTDC_'+s)))
    req+= [('FDCAN1_TX',sig('FDCAN1_TX')),('FDCAN1_RX',sig('FDCAN1_RX'))]
    req+= [(f'I2C{i2c}_SDA',sig(f'I2C{i2c}_SDA')),(f'I2C{i2c}_SCL',sig(f'I2C{i2c}_SCL'))]
    req+= [(f'{uart}_TX (debug)',sig(f'{uart}_TX'))]
    req+= [('LED_DATA (SPI MOSI or TIM ch)',rx(r'(SPI\d_MOSI|TIM\d+_CH\d)'))]
    req+= [('BL_PWM (TIM ch)',rx(r'TIM\d+_CH\d'))]
    req+= [('ADC buttons',adc),('ADC VIN',adc),('ADC IS_L',adc),('ADC IS_R',adc)]
    gpio=['DISP_CS','DISP_SCL','DISP_SDA','DISP_RESET','CAN_STBY','BTS_L_IN0','BTS_L_IN1','BTS_R_IN0','BTS_R_IN1',
          'BTS_L_DEN','BTS_R_DEN','BTS_DSEL','LED_DOUT_RETURN','STATUS_LED']
    req+=[(g,anyio) for g in gpio]
    if flash:
        p=f'OCTOSPIM_P{octo_port}'
        for s in ('CLK','NCS','IO0','IO1','IO2','IO3'): req.append((f'{p}_{s}',sig(f'{p}_{s}')))
    return req
def match(req):
    m={}  # pin->req idx
    def try_(i,seen):
        for n in free:
            if n in seen or not req[i][1](n): continue
            seen.add(n)
            if n not in m or try_(m[n],seen): m[n]=i; return True
        return False
    # match constrained signals first
    order=sorted(range(len(req)),key=lambda i:sum(req[i][1](n) for n in free))
    for i in order:
        if not try_(i,set()): return None,req[i][0]
    return {req[i][0]:n for n,i in m.items()},None
print(f'{sys.argv[1]}: {len(pins)} I/O, {len(fixed)} reserved (SWD, HSE, LSE, BOOT0), {len(free)} usable')
for flash in (False,True):
    best=None;fails=set()
    for port,i2c,uart in itertools.product((1,2),range(1,7),('USART1','USART2','USART3','UART4','UART5','LPUART1')):
        if not flash and port==2: continue
        req=build(port,i2c,flash,uart)
        a,f=match(req)
        if a:
            if best is None: best=(port,i2c,uart,a,req)
        else: fails.add(f)
    print(f'\n=== flash={flash}: ', 'FITS' if best else 'NO FIT', f'(failing signals in some combos: {sorted(fails)})')
    if best:
        port,i2c,uart,a,req=best
        print(f'  e.g. OCTOSPI port P{port}, I2C{i2c}, {uart}; {len(req)} pins used, {len(free)-len(req)} spare')
        if '-v' in sys.argv:
            for k,v in sorted(a.items(),key=lambda kv:kv[1]): print(f'    {v:12s} {k}')
        # count viable combos
        ok=[(p,i,u) for p,i,u in itertools.product((1,2),range(1,7),('USART1','USART2','USART3','UART4','UART5','LPUART1')) if (flash or p==1) and match(build(p,i,flash,u))[0]]
        print(f'  viable instance combos: {len(ok)}; OCTOSPI ports: {sorted(set(x[0] for x in ok)) if flash else "-"}; I2C: {sorted(set(x[1] for x in ok))}')
print('\nCandidate pins per signal (LTDC + OCTOSPI P1):')
for s in [f'LTDC_{c}{i}' for c in 'RGB' for i in range(8)]+['LTDC_'+x for x in ('CLK','HSYNC','VSYNC','DE')]+[f'OCTOSPIM_P1_{x}' for x in ('CLK','NCS','IO0','IO1','IO2','IO3')]:
    c=[n.split(' ')[0] for n in free if s in pins[n]]
    print(f'  {s:18s} {len(c)}: {" ".join(c)}')
