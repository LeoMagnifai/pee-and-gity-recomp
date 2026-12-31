#!/usr/bin/env python3
"""fsm2wav.py: rendering P&G Special songs to WAV via an OPL2 emulator (pyopl).
Port of the AdLib driver (393D:xxxx) and the player (3542:xxxx) from P-G_SP.EXE.
Usage: python3 fsm2wav.py <game_dir> <output_dir> [song numbers] [--loops N] [--max-sec S]
"""
import sys, os, struct, wave
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fsm import load_index, parse_song, load_bank
import pyopl
# Tables from the DS (segment 3D42 in Ghidra) of P-G_SP.EXE; offsets: FNUM 2738, ROW 2918, OCT 28B8, SLOT_MEL 29ED, SLOT_RHY 29FF,
# OPREG 2A15, ISCAR 2A27, CHAN_MEL 2A39, CHAN_RHY 2A4B, RHYBIT 2972
FNUM = [[690, 692, 695, 697, 700, 702, 705, 707, 710, 713, 715, 718, 720, 723, 726, 728], [731, 733, 736, 739, 741, 744, 747, 749, 752, 755, 758, 760, 763, 766, 769, 771], [774, 777, 780, 783, 785, 788, 791, 794, 797, 800, 803, 806, 809, 811, 814, 817], [820, 823, 826, 829, 832, 835, 838, 841, 844, 847, 850, 854, 857, 860, 863, 866], [869, 872, 875, 879, 882, 885, 888, 891, 895, 898, 901, 904, 908, 911, 914, 917], [921, 924, 927, 931, 934, 937, 941, 944, 948, 951, 955, 958, 961, 965, 968, 972], [975, 979, 983, 986, 990, 993, 997, 1000, 1004, 1008, 1011, 1015, 1019, 1022, -511, -509], [-507, -505, -504, -502, -500, -498, -496, -494, -492, -490, -488, -486, -484, -482, -480, -479], [-477, -475, -473, -471, -469, -467, -465, -463, -460, -458, -456, -454, -452, -450, -448, -446], [-444, -442, -440, -438, -436, -433, -431, -429, -427, -425, -423, -420, -418, -416, -414, -412], [-409, -407, -405, -403, -401, -398, -396, -394, -391, -389, -387, -385, -382, -380, -378, -375], [-373, -371, -368, -366, -363, -361, -359, -356, -354, -351, -349, -347, -344, -342, -339, -337]]
ROW = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]
OCT = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7]
SLOT_MEL = [0, 3, 1, 4, 2, 5, 6, 9, 7, 10, 8, 11, 12, 15, 13, 16, 14, 17]
SLOT_RHY = [0, 3, 1, 4, 2, 5, 6, 9, 7, 10, 8, 11, 12, 15, 16, 255, 14, 255, 17, 255, 13, 255]
OPREG = [0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 16, 17, 18, 19, 20, 21]
ISCAR = [0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1]
CHAN_MEL = [0, 1, 2, 0, 1, 2, 3, 4, 5, 3, 4, 5, 6, 7, 8, 6, 7, 8]
CHAN_RHY = [0, 1, 2, 0, 1, 2, 3, 4, 5, 3, 4, 5, 6, 10, 8, 6, 7, 9]
RHYBIT = [6, 7, 8, 9, 10, 11, 16, 8, 4, 2, 1]

RATE = 49716

class Drv:
    def __init__(s, rhythm, chip):
        s.chip = chip; s.rhy = rhythm
        s.reg = {}
        s.nvoice = 11 if rhythm else 9
        s.slot = [[0]*14 for _ in range(18)]       # ksl,mult,fb,att,sus,eg,dec,rel,tl,am,vib,ksr,con,wave
        s.vol = [0x7f]*11; s.note = [0]*11; s.bend = [0x2000]*11; s.keyon = [0]*11; s.b0 = [0]*11
        s.perc = 0; s.rng = 1; s.waveen = 0x20
        s.w(1, s.waveen)
        # initial operators 03DA: zeros (the default patches from DS:297D do not affect the music: songs set their own instruments)
        for op in range(18): s.refresh(op)
        s.bd()
    def w(s, r, v):
        s.reg[r] = v & 0xff; s.chip.writeReg(r, v & 0xff)
    def chan(s, op): return (CHAN_RHY if s.rhy else CHAN_MEL)[op]
    def bd(s): s.w(0xBD, (0x20 if s.rhy else 0) | s.perc)
    def refresh(s, op):           # 05BB
        p = s.slot[op]; r = OPREG[op]
        s.bd(); s.w(8, 0)
        s.volume(op)
        if ISCAR[op] == 0: s.w(CHAN_MEL[op] + 0xC0, (p[2] << 1) | (1 if p[12] == 0 else 0))
        s.w(r + 0x60, (p[3] << 4) | (p[6] & 15))
        s.w(r + 0x80, (p[4] << 4) | (p[7] & 15))
        s.w(r + 0x20, (0x80 if p[9] else 0) + (0x40 if p[10] else 0) + (0x20 if p[5] else 0) + (0x10 if p[11] else 0) + (p[1] & 15))
        s.w(r + 0xE0, (p[13] & 3) if s.waveen else 0)
    def volume(s, op):            # 05FF
        p = s.slot[op]; ch = s.chan(op)
        u = 0x3f - (p[8] & 0x3f)
        if ISCAR[op] != 0 or p[12] == 0 or (s.rhy and ch >= 7):
            u = (u * s.vol[ch] + 0x40) >> 7
        s.w(OPREG[op] + 0x40, (0x3f - u) | (p[0] << 6))
    def set_inst(s, v, ins):      # 017C; ins = dict from load_bank
        if v >= s.nvoice: return
        pair = (SLOT_RHY if s.rhy else SLOT_MEL)[v*2:v*2+2]
        for k, op in enumerate(pair):
            if op == 255: continue
            s.slot[op] = list(ins['op'][k]) + [ins['wave'][k] & 3]
            s.refresh(op)
    def set_vol(s, v, x):         # 0228
        if v >= s.nvoice: return
        s.vol[v] = min(x, 0x7f)
        pair = (SLOT_RHY if s.rhy else SLOT_MEL)[v*2:v*2+2]
        for op in pair:
            if op != 255: s.volume(op)
    def freq(s, v):               # 08DD + 392C:0006
        n = s.note[v]; b = s.bend[v]
        if b != 0x2000: x = ((b - 0x2000) >> 5) * s.rng + (n << 8)
        else: x = n << 8
        i = (x + 8) >> 4
        i = max(0, min(0x5ff, i))
        fn = FNUM[ROW[i >> 4]][i & 15]
        oc = OCT[i >> 4] - 1
        if fn < 0: oc += 1
        if oc < 0: oc += 1; fn >>= 1
        s.w(0xA0 + v, fn & 0xff)
        s.b0[v] = ((fn >> 8) & 3) + oc * 4 + s.keyon[v]
        s.w(0xB0 + v, s.b0[v])
    def bend_set(s, v, x):        # 029D
        if (not s.rhy and v < 9) or v < 7:
            s.bend[v] = min(x, 0x3fff); s.freq(v)
    def key_on(s, v, n):          # 02D8
        n = max(0, n - 12)
        if (not s.rhy and v < 9) or v < 6:
            s.note[v] = n; s.keyon[v] = 0x20; s.freq(v)
        elif s.rhy and v < 11:
            if v == 6: s.note[6] = n; s.freq(6)
            elif v == 8 and s.note[8] != n:
                s.note[8] = n; s.note[7] = n + 7; s.freq(8); s.freq(7)
            s.perc |= RHYBIT[v]; s.bd()
    def key_off(s, v):            # 037C
        if (not s.rhy and v < 9) or v < 6:
            s.keyon[v] = 0; s.b0[v] &= 0xdf; s.w(0xB0 + v, s.b0[v])
        elif s.rhy and v < 11:
            s.perc &= ~RHYBIT[v]; s.bd()
    def init_rhythm_freq(s):      # 00A1 00A1 in rhythm mode
        s.note[8] = 0x18; s.freq(8); s.note[7] = 0x1f; s.freq(7)

def render(song, bank, loops=1, max_sec=None, gain=1.0):
    chip = pyopl.opl(RATE, 2, 1)
    d = Drv(song.rhythm, chip)
    if song.rhythm: d.init_rhythm_freq()
    inst = {}
    for i, n in enumerate(song.names):
        if n.lower() in bank: inst[i] = bank[n.lower()]
    chvel = [-1]*16
    out = bytearray(); t_rate = None
    cur = 0.0       # time in seconds up to which audio has been generated
    def gen(sec):
        nonlocal cur
        target = int(round((cur + sec) * RATE)); have = int(round(cur * RATE))
        n = target - have; cur += sec
        while n > 0:
            m = min(n, 512); buf = bytearray(2*m); chip.getSamples(buf); out.extend(buf); n -= m
    tick_hz = None; t_last = 0
    evs = [e for e in song.events]
    for lp in range(loops):
        t_last = 0
        for (t, st, data) in evs:
            if max_sec and cur > max_sec: break
            if tick_hz and t > t_last: gen((t - t_last) / tick_hz)
            t_last = t
            k = st & 0xF0; ch = st & 15
            if st == 0xFC: break
            if k == 0xF0:
                b = data; tick_hz = 4 * song.base * (b[2] + b[3] / 128.0)
            elif k == 0xC0:
                if data[0] in inst: d.set_inst(ch, inst[data[0]])
            elif k == 0xA0:
                d.set_vol(ch, data[0])
            elif k == 0xE0:
                d.bend_set(ch, ((data[1] << 8) + data[0]) >> 1)
            elif k in (0x80, 0x90):
                note, vel = data
                d.key_off(ch)
                if k == 0x80 or vel != 0:
                    if chvel[ch] != vel:
                        chvel[ch] = vel; d.set_vol(ch, vel)
                    d.key_on(ch, note)
        if tick_hz and song.end_tick > t_last: gen((song.end_tick - t_last) / tick_hz)
    # end: fade-out
    for v in range(11): d.key_off(v)
    gen(0.5)
    return bytes(out)

def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    g, outd = a[0], a[1]
    sel = [int(x) for x in a[2:]] or list(range(16))
    loops = 1; mx = None
    if '--loops' in sys.argv: loops = int(sys.argv[sys.argv.index('--loops')+1])
    if '--max-sec' in sys.argv: mx = float(sys.argv[sys.argv.index('--max-sec')+1])
    os.makedirs(outd, exist_ok=True)
    songs = load_index(g + '/FSM.DAT', g + '/FSM.IND'); bank = load_bank(g + '/P&G-SPE.FS2')
    for i in sel:
        s = parse_song(songs[i]); pcm = render(s, bank, loops, mx)
        p = os.path.join(outd, 'song%02d.wav' % i)
        with wave.open(p, 'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(pcm)
        import array
        a16 = array.array('h'); a16.frombytes(pcm)
        print(i, 'rhythm' if s.rhythm else 'melodic', '%.1f c' % (len(a16)/RATE), 'peak', max(abs(x) for x in a16), 'rms %.0f' % (sum(x*x for x in a16)/len(a16))**0.5)
if __name__ == '__main__': main()
