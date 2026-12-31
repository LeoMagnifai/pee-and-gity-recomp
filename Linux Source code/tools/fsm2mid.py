#!/usr/bin/env python3
"""Export of P&G Special songs (FSM.DAT/FSM.IND) to standard MIDI files (format 1).
Usage: python3 fsm2mid.py <game dir> <output dir> [song numbers]
- Melodic OPL voices 0..5 (0..8 in song 15) -> MIDI channels 1..6 (1..9); percussion voices 6..10 -> channel 10:
  6 BD=36, 7 SD=38, 8 TOM=45, 9 CYM=49, 10 HH=42 (in OPL rhythm mode the pitch of percussion is meaningless).
- Note pitch = the file's note number (69 = 440 Hz). Channel volume (note velocity and 0xA0 events) -> CC7; note velocity is 100.
- Pitch bend 14-bit, range 1 semitone (RPN 0). The GM program is chosen by OPL instrument name (GM table below, partly guesswork);
  the original instrument name is written to a marker (Text) and to the track name.
- Tempo 120 BPM, PPQ = ticks per second / 2, so one file tick = one MIDI tick; a tempo change in the file is converted to BPM.
- Markers 'loop start' / 'loop end' show the loop boundaries.
"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fsm

GM = {  # OPL instrument name -> GM program (0-based). '?' in a comment: unclear from the name, the choice is tentative
 'guitarac':25,'o1':19,'o2':19,'phgpiano':0,'amagedon':80,'b2':33,'bdrum-ok':None,'esnare00':None,'tom1':None,'cymcrash':None,'clhihat0':None,
 'clar1':71,'organ2':16,'organ1':16,'meltom00':117,'elbass8':33,'sn6':None,'s-piano6':0,'vibrells':11,'dbkick00':None,'tomtom00':None,
 'mb1':12,'odrive00':29,'ann-gt!':25,'violin1a':40,'cat':80,'elb10':33,'bdrum2m':None,'hbs-t_tm':None,'cleargt':27,'stadlib':81,'r-string':48,
 'synbass6':38,'logdrum1':None,'jazzguit':26,'elflute1':73,'sn5':None,'hh1':None,'elb7_1':33,'elcflut1':73,'sf!':98,'marimba1':12,'elsnare':None,
 'chick1':None,'sss-abs3':89,'t2':80,'x-bdm04':None,'moogsynt':81,'hh2':None,'newlead2':80,'gansei3':80,'megagt1':30,'annguit1':25,'ophihat1':None,
 'real0003':73,'ocarina':79,'gg3\'':80,'j-bell':14,'elb5':33,'bells':14,'handbell':9,'elflute2':73,'-s':80}
PERC = {6:36, 7:38, 8:45, 9:49, 10:42}

def vlq(n):
    b = [n & 0x7f]; n >>= 7
    while n: b.append((n & 0x7f) | 0x80); n >>= 7
    return bytes(reversed(b))

def chunk(tag, data): return tag + struct.pack('>I', len(data)) + data

class Trk:
    def __init__(s): s.ev = []   # (tick, order, bytes)
    def add(s, t, b, o=1): s.ev.append((t, o, b))
    def meta(s, t, typ, data, o=0): s.add(t, bytes([0xFF, typ]) + vlq(len(data)) + data, o)
    def bytes(s, end):
        out = bytearray(); last = 0
        for t, o, b in sorted(s.ev, key=lambda e: (e[0], e[1])):
            out += vlq(t - last) + b; last = t
        out += vlq(max(0, end - last)) + b'\xff\x2f\x00'
        return chunk(b'MTrk', bytes(out))

def convert(song, idx):
    tempos = [(t, 4 * song.base * (d[2] + d[3] / 128.0)) for (t, st, d) in song.events if st == 0xF0]
    hz0 = tempos[0][1] if tempos else 480.0
    ppq = int(round(hz0 / 2))
    nv = 11 if song.rhythm else 9
    tracks = {}
    def trk(v):
        if v not in tracks: tracks[v] = Trk()
        return tracks[v]
    ctrl = Trk()
    ctrl.meta(0, 0x03, ('P&G Special song %02d' % idx).encode())
    ctrl.add(0, b'\xf0\x0a\x41\x10\x42\x12\x40\x00\x7f\x00\x41\xf7')   # GS Reset
    ctrl.meta(0, 0x06, b'loop start')
    ctrl.meta(song.end_tick, 0x06, b'loop end')
    for t, hz in tempos:
        bpm = 120.0 * hz / hz0
        ctrl.meta(t, 0x51, int(round(60e6 / bpm)).to_bytes(3, 'big'))
    def mch(v): return 9 if (song.rhythm and v >= 6) else v
    cur_prog = {}; vol = {}; active = {}   # active[v] = (note, midi ch)
    instname = {}
    for (t, st, d) in song.events:
        k = st & 0xF0; v = st & 15
        if st == 0xFC or k == 0xF0 or v >= nv: continue
        tr = trk(v); ch = mch(v)
        perc = song.rhythm and v >= 6
        if k == 0xC0:
            nm = song.names[d[0]] if d[0] < len(song.names) else '?'
            instname[v] = nm
            if not perc:
                p = GM.get(nm.lower()); p = 80 if p is None else p
                tr.add(t, bytes([0xC0 | ch, p]), 2)
                tr.meta(t, 0x06, ('OPL instrument: %s -> GM %d' % (nm, p + 1)).encode())
            else:
                tr.meta(t, 0x06, ('OPL percussion: %s' % nm).encode())
        elif k == 0xA0 or (k in (0x80, 0x90) and d[1] != vol.get(v)):
            val = d[0] if k == 0xA0 else d[1]
            if k == 0xA0 or val != 0:
                vol[v] = val
                if not perc: tr.add(t, bytes([0xB0 | ch, 7, min(127, val)]), 2)
        if k == 0xE0 and not perc:
            val = ((d[1] << 8) + d[0]) >> 1
            tr.add(t, bytes([0xE0 | ch, val & 0x7f, (val >> 7) & 0x7f]), 3)
        if k in (0x80, 0x90):
            note, vel = d
            if not perc and v in active:
                n0, c0 = active.pop(v); tr.add(t, bytes([0x80 | c0, n0, 0]), 0)
            if k == 0x80 or vel != 0:
                if perc:
                    pn = PERC[v]; tr.add(t, bytes([0x99, pn, 100]), 4); tr.add(t + max(1, ppq // 8), bytes([0x89, pn, 0]), 0)
                else:
                    tr.add(t, bytes([0x90 | ch, min(127, note), 100]), 4); active[v] = (min(127, note), ch)
    for v, (n0, c0) in active.items(): trk(v).add(song.end_tick, bytes([0x80 | c0, n0, 0]), 0)
    # initialization: RPN bend range 1 semitone, volume
    for v, tr in tracks.items():
        if song.rhythm and v >= 6: continue
        ch = mch(v)
        for b in ([0xB0|ch,101,0],[0xB0|ch,100,0],[0xB0|ch,6,1],[0xB0|ch,38,0],[0xB0|ch,101,127],[0xB0|ch,100,127]): tr.add(0, bytes(b), -1)
    # tracks: a control track + one per voice; percussion is merged into one
    out = [ctrl.bytes(song.end_tick)]
    perc_tr = Trk(); pnames = []
    for v in sorted(tracks):
        tr = tracks[v]
        if song.rhythm and v >= 6:
            perc_tr.ev += tr.ev; continue
        nm = instname.get(v, 'voice %d' % v)
        tn = ('Voice %d: %s' % (v, nm)).encode(); tr.ev.append((0, -2, b'\xff\x03' + vlq(len(tn)) + tn))
        out.append(tr.bytes(song.end_tick))
    if perc_tr.ev:
        perc_tr.ev.append((0, -2, b'\xff\x03\x0cDrums (6-10)'))
        out.append(perc_tr.bytes(song.end_tick))
    return chunk(b'MThd', struct.pack('>HHH', 1, len(out), ppq)) + b''.join(out), ppq

def main():
    g, outd = sys.argv[1], sys.argv[2]
    sel = [int(x) for x in sys.argv[3:]] or list(range(16))
    os.makedirs(outd, exist_ok=True)
    songs = fsm.load_index(g + '/FSM.DAT', g + '/FSM.IND')
    for i in sel:
        s = fsm.parse_song(songs[i]); data, ppq = convert(s, i)
        open(os.path.join(outd, 'song%02d.mid' % i), 'wb').write(data)
        print(i, 'ppq', ppq, len(data), 'bytes')
if __name__ == '__main__': main()
