#!/usr/bin/env python3
"""Creative VOC to WAV converter (8-bit, mono). Usage: voc2wav.py in.voc out.wav"""
import struct, sys, wave
def parse(b):
    assert b[:8] in (b'Creative', b'Saintcom'), 'not a VOC'  # Saintcom: same format with a different signature
    pos = struct.unpack_from('<H', b, 20)[0]
    data = bytearray(); rate = None; info = []
    while pos < len(b):
        t = b[pos]
        if t == 0: break
        ln = b[pos+1] | b[pos+2] << 8 | b[pos+3] << 16
        blk = b[pos+4:pos+4+ln]
        if t == 1:
            r = 1000000 // (256 - blk[0]); codec = blk[1]
            assert codec == 0, f'codec {codec}'
            rate = rate or r; data += blk[2:]; info.append(('data', r))
        elif t == 2: data += blk
        elif t == 3: info.append(('silence', struct.unpack_from('<H', blk, 0)[0]))
        elif t == 6: info.append(('repeat', struct.unpack_from('<H', blk, 0)[0]))
        elif t == 7: info.append(('endrepeat',))
        else: info.append(('type', t))
        pos += 4 + ln
    return rate, bytes(data), info
GAME_RATE = 8192  # the game starts playback at 0x2000 Hz (348D:0001/0016 -> 34B8:04B6)
def load(path):
    """Returns 8-bit unsigned samples. The game files come in four kinds:
    Creative VOC, Saintcom VOC, RIFF WAVE (extension .VOC) and raw PCM (ITEM.VOC)."""
    b = open(path, 'rb').read()
    if b[:4] == b'RIFF':
        w = wave.open(path); return w.readframes(w.getnframes()), 'wave'
    if b[:8] in (b'Creative', b'Saintcom'):
        return parse(b)[1], 'voc'
    return b, 'raw'
if __name__ == '__main__':
    data, kind = load(sys.argv[1])
    w = wave.open(sys.argv[2], 'wb'); w.setnchannels(1); w.setsampwidth(1); w.setframerate(GAME_RATE)
    w.writeframes(data); w.close()
    print(sys.argv[1], kind, len(data), round(len(data)/GAME_RATE, 2), 's')
