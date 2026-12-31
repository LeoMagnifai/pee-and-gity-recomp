#!/usr/bin/env python3
"""Reader for P&G Special music: FSM.DAT/FSM.IND (songs) and P&G-SPE.FS2 (AdLib BNK instrument bank).
Song format (per 3542:02B6 and 3542:0A29):
  +0x00 u16 version (1)     +0x24 u16 ?     +0x2A u32 event stream size
  +0x3A u16 mode (low byte != 0: rhythm mode, 6 melodic channels + 5 percussion; 0: 9 melodic)
  +0x3C u16 tempo base (c020)   +0x47 event stream (size bytes)
  after the stream: 1 byte, u16 N, N instrument names of 9 bytes each.
Events: [status (if < 0x80, the previous one is used)] [data] [delta]; a chain of 0xF8 (skip) may follow the delta.
  0x80|ch note, vel      note on (the previous note is turned off first), vel sets the channel volume
  0x90|ch note, vel      same, but vel == 0 only turns the note off
  0xA0|ch vol            channel volume
  0xC0|ch idx            instrument (index into the song's name list)
  0xE0|ch lo, hi         pitch bend = ((hi << 8) + lo) >> 1, center 0x2000
  0xF0 5 bytes            tempo: T = base * (b[2] + b[3]/128), b = 5 data bytes
  0xFC after the delta      end of song (jump to the start of the stream)
"""
import struct, sys, json

class Song:
    pass

def load_index(path_dat, path_ind):
    ind = open(path_ind, 'rb').read(); dat = open(path_dat, 'rb').read()
    n = len(ind) // 4
    offs = list(struct.unpack('<%dI' % n, ind)) + [len(dat)]
    return [dat[offs[i]:offs[i+1]] for i in range(n)]

def parse_song(r):
    s = Song()
    s.version = struct.unpack_from('<H', r, 0)[0]
    size = struct.unpack_from('<I', r, 0x2a)[0]
    mode = struct.unpack_from('<H', r, 0x3a)[0]
    s.rhythm = (mode & 0xff) != 0
    s.base = struct.unpack_from('<H', r, 0x3c)[0]
    s.stream = r[0x47:0x47 + size]
    n = struct.unpack_from('<H', r, 0x47 + size + 1)[0]
    p = 0x47 + size + 3
    s.names = [r[p + 9*i:p + 9*i + 9].split(b'\0')[0].decode('ascii', 'replace') for i in range(n)]
    s.events = []   # (tick, status, data tuple)
    b = s.stream; pos = 0; st = 0; t = 0; s.loop_tick = None
    DL = {0x80: 2, 0x90: 2, 0xA0: 1, 0xC0: 1, 0xE0: 2, 0xF0: 5}
    while pos < len(b):
        if b[pos] >= 0x80:
            st = b[pos]; pos += 1
        k = st & 0xF0
        nd = DL[k]
        data = tuple(b[pos:pos+nd]); pos += nd
        s.events.append((t, st, data))
        while True:
            d = b[pos]; pos += 1
            if pos < len(b) and b[pos] == 0xFC:
                s.events.append((t + d, 0xFC, ())); pos = len(b); t += d; break
            if d != 0xF8:
                t += d; break
        if pos < len(b) and b[pos] == 0xFC: break
    s.end_tick = t
    return s

def load_bank(path):
    b = open(path, 'rb').read()
    assert b[2:8] == b'ADLIB-'
    used, total, name_off, data_off = struct.unpack_from('<HHII', b, 8)
    inst = {}
    for i in range(used):
        idx, flag = struct.unpack_from('<HB', b, name_off + 12*i)
        name = b[name_off + 12*i + 3:name_off + 12*i + 12].split(b'\0')[0].decode('ascii', 'replace')
        rec = b[data_off + idx*30:data_off + idx*30 + 30]
        inst[name.lower()] = dict(perc=rec[0], voice=rec[1], op=[list(rec[2:15]), list(rec[15:28])], wave=[rec[28], rec[29]])
    return inst

if __name__ == '__main__':
    g = sys.argv[1]
    songs = load_index(g + '/FSM.DAT', g + '/FSM.IND')
    bank = load_bank(g + '/P&G-SPE.FS2')
    print('bank:', len(bank), 'instruments')
    for i in range(16):
        s = parse_song(songs[i])
        tempo = [e for e in s.events if e[1] == 0xF0]
        print(i, 'rhythm' if s.rhythm else 'melodic', 'base', s.base, 'events', len(s.events), 'ticks', s.end_tick, 'tempo events', len(tempo),
              'not in bank:', [n for n in s.names if n.lower() not in bank])
