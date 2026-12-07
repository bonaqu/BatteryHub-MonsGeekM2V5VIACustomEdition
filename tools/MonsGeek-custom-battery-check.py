"""One-shot read-only check for the experimental MonsGeek M2 V5 battery getter.
Requires Python hidapi. No flashing or configuration writes.
"""
import argparse
import tempfile
import time
from pathlib import Path

VID, PID, IFACE, PAGE, USAGE = 0x342D, 0xE4D3, 2, 0xFF60, 0x0061
CMD = bytes.fromhex('08 00 07')
FRAME = b'\x00' + CMD.ljust(32, b'\x00')
SIGNATURE = b'M2\x01'


def matches(item):
    return all(item.get(k) == v for k,v in (('vendor_id',VID),('product_id',PID),('interface_number',IFACE),('usage_page',PAGE),('usage',USAGE)))


def parse(report):
    r = bytes(report)
    if len(r) == 33 and r[0] == 0:
        r = r[1:]
    if len(r) != 32:
        return 'unrelated', None
    if r[:3] == b'\xff\x00\x07':
        return 'unhandled', None
    if r[:3] != CMD:
        return 'unrelated', None
    if r[4:7] != SIGNATURE:
        return 'wrong-signature', None
    if r[3] == 255:
        return 'unavailable', None
    if r[3] > 100:
        return 'invalid', None
    return 'level', r[3]


def self_test():
    assert len(FRAME) == 33 and FRAME[:4] == b'\x00\x08\x00\x07'
    for i in range(256):
        r = (CMD + bytes([i]) + SIGNATURE).ljust(32,b'\x00')
        want = ('level',i) if i<=100 else ('unavailable',None) if i==255 else ('invalid',None)
        assert parse(r)==want and parse(b'\x00'+r)==want
    assert parse(CMD.ljust(32,b'\x00'))==('wrong-signature',None)
    assert parse(b'\xff\x00\x07'.ljust(32,b'\x00'))==('unhandled',None)
    assert parse(b'\x01')==('unrelated',None)
    assert matches(dict(vendor_id=VID,product_id=PID,interface_number=IFACE,usage_page=PAGE,usage=USAGE))
    assert not matches(dict(vendor_id=VID,product_id=PID,interface_number=0,usage_page=PAGE,usage=USAGE))
    print('Self-test OK: 256 values, both report formats, signature, device filter. Hardware not tested.')


def run(log):
    log('MonsGeek M2 V5 experimental battery getter: one-shot read-only check')
    log('Target: 342D:E4D3 | interface 2 | FF60:0061')
    dev = None
    try:
        import hid
        items = [i for i in hid.enumerate(VID,PID) if matches(i)]
        log(f'Matching collections: {len(items)}')
        if len(items) != 1:
            log('STOP: expected exactly one matching receiver collection.')
            return 2
        dev = hid.device()
        dev.open_path(items[0]['path'])
        for attempt in range(2):
            for _ in range(16):
                if not dev.read(33,1): break
            log(f'Attempt {attempt+1}; TX: {FRAME.hex(" ").upper()}')
            n=dev.write(FRAME)
            if n!=len(FRAME):
                log(f'Incomplete write: {n}'); return 2
            deadline=time.monotonic()+1.2
            while time.monotonic()<deadline:
                r=dev.read(33,max(1,int((deadline-time.monotonic())*1000)))
                if not r: break
                log('RX: '+bytes(r).hex(' ').upper())
                state,level=parse(r)
                if state=='unrelated': continue
                if state=='level':
                    log(f'RESULT: {level}% (last reported sample; freshness is not guaranteed).')
                    return 0
                log('RESULT: '+state)
                return 1
        log('RESULT: timeout; no matching reply')
        return 1
    except (ImportError,OSError,RuntimeError,ValueError,AttributeError) as e:
        log('ERROR: '+str(e));return 2
    finally:
        if dev is not None:
            try:dev.close()
            except Exception:pass


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--self-test',action='store_true')
    if p.parse_args().self_test:
        self_test();return 0
    lines=[]
    def log(s):
        lines.append(str(s));print(s,flush=True)
    try:return run(log)
    finally:
        f=Path(tempfile.gettempdir())/'MonsGeek-custom-battery-check.txt'
        f.write_text('\n'.join(lines)+'\n',encoding='utf-8')
        print('Saved report: '+str(f))

if __name__=='__main__':raise SystemExit(main())
