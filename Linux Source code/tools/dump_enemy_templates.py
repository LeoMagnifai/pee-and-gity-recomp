#!/usr/bin/env python3
"""Dump of enemy templates from DATA.DAT (records 7, 9, 10-16): 99-byte header + N * 1507 bytes.
Usage: dump_enemy_templates.py DATA.DAT DATA.IND out.json"""
import struct, sys, json
dat = open(sys.argv[1], 'rb').read()
ind = open(sys.argv[2], 'rb').read()
off = struct.unpack('<43I', ind[:172])
# (counter, length, table base, step, frame offset, dx offset, dy offset)
S3, S6 = 3, 6
STATES = {
 0x00: (3, 5, 0x3c, S3), 0x03: (6, 8, 0x3f, S3), 0x04: (9, 0xb, 0x57, S3),
 0x09: (0x15, 0x17, 0x24f, S3), 0x0c: (0x1b, 0x1d, 0x282, S3), 0x0d: (0x1e, 0x20, 0x2be, S3),
 0x0e: (0x21, 0x23, 0x2fa, S3), 0x0f: (0x0c, 0x0e, 0x6f, S6), 0x10: (0x0f, 0x11, 0xe7, S6),
 0x11: (0x12, 0x14, 0x15f, S6), 0x14: (0x2a, 0x2c, 0x3bd, S6), 0x15: (0x2d, 0x2f, 0x435, S6),
 0x16: (0x30, 0x32, 0x4ad, S6), 0x17: (0x33, 0x35, 0x525, S6),
 0x32: (0x36, 0x38, 0x372, S3), 0x33: (0x39, 0x3b, 0x3ae, S3), 0x65: (0x24, 0x26, 0x336, S3)}
def tpl(b):
    out = {'type': struct.unpack_from('<H', b, 1457)[0], 'slot': struct.unpack_from('<H', b, 1455)[0],
           'hp': struct.unpack_from('<h', b, 1445)[0], 'hp_max': struct.unpack_from('<h', b, 1447)[0],
           'dmg_melee_0xF': struct.unpack_from('<h', b, 1449)[0], 'dmg_special': struct.unpack_from('<h', b, 1451)[0],
           'armored_flag_1505': struct.unpack_from('<h', b, 1505)[0], 'start_state': b[1], 'states': {}}
    for s, (c, l, base, st) in STATES.items():
        n = b[l]
        recs = []
        for k in range(min(n + 1, 40)):
            p = base + k * st
            if st == 3: recs.append({'frame': struct.unpack_from('<b', b, p)[0], 'dx': struct.unpack_from('<b', b, p+1)[0], 'dy': struct.unpack_from('<b', b, p+2)[0]})
            else: recs.append({'frame': struct.unpack_from('<h', b, p)[0], 'dx': struct.unpack_from('<h', b, p+2)[0], 'dy': struct.unpack_from('<h', b, p+4)[0]})
        out['states'][hex(s)] = {'length': n, 'records': recs}
    return out
res = {}
for r in [7, 9, 10, 11, 12, 13, 14, 15, 16]:
    end = off[r+1]
    cnt = (end - off[r] - 99) // 1507
    res[r] = [tpl(dat[off[r]+99+i*1507: off[r]+99+(i+1)*1507]) for i in range(cnt)]
json.dump(res, open(sys.argv[3], 'w'), indent=1)
