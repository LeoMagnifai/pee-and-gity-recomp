#!/usr/bin/env python3
"""Generator of raster UI fonts for Korean and Chinese: assets/lang/ui_ko.fnt, ui_zh.fnt.
Takes all non-ASCII characters from assets/lang/ui_<ko|zh>.txt and draws them with the Noto Sans CJK Bold font (KR / TC) at sizes 11 and 16 px.
Format: "PGUI", u32 n, then n records of 40 bytes: u32 code, u8 width-9, u8 width-16, u16 rows9[16]... (see below).
Record: u32 cp; u8 adv11; u8 adv16; u16 r11[11] (bit 10 - leftmost column); u16 r16[16] (bit 15 - leftmost column) = 4+2+22+32 = 60 bytes.
Usage: python3 tools/mk_ui_font.py assets/lang [ko|zh]"""
import sys, struct
from PIL import Image, ImageDraw, ImageFont
FONT = '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'
IDX = {'ko': 1, 'zh': 3}
def render(ch, face, px):
    wt = 'Medium' if px <= 11 else 'Bold'
    K = 8; N = px * K
    big = Image.new('L', (N + 2 * K, N + 2 * K), 0)
    f = ImageFont.truetype(FONT.replace('Bold', wt), N, index=face)
    ImageDraw.Draw(big).text((K, K + int(N * 0.86)), ch, font=f, fill=255, anchor='ls')
    small = big.resize((px + 2, px + 2), Image.BOX)   # margin of 1 px all around: punctuation marks and ascenders/descenders
    pix = small.load(); rows = []
    for y in range(1, px + 1):
        r = 0
        for x in range(1, px + 1):
            r = (r << 1) | (1 if pix[x, y] >= (90 if px <= 11 else 110) else 0)
        rows.append(r)
    return rows
PIX = {'zh': (('tools/fonts/Cubic_11.ttf', 12, 1, 1), ('tools/fonts/unifont-16.0.04.otf', 16, 0, 0)),
       'ko': (('tools/fonts/Galmuri11.ttf', 12, 0, 1), ('tools/fonts/Galmuri14.ttf', 15, 0, 0))}
def render_pixel(ch, path, size, px, ox, oy):
    # ready-made pixel font (no anti-aliasing): take a px x px square with offset (ox, oy)
    im = Image.new('L', (size * 2, size * 2), 0); dr = ImageDraw.Draw(im); dr.fontmode = '1'
    dr.text((0, 0), ch, font=ImageFont.truetype(path, size), fill=255); pix = im.load(); rows = []
    for y in range(px):
        r = 0
        for x in range(px): r = (r << 1) | (1 if pix[x + ox, y + oy] > 127 else 0)
        rows.append(r)
    return rows
def main(d):
    for lg in (sys.argv[2:] or ['ko', 'zh']):
        txt = open(f'{d}/ui_{lg}.txt', encoding='utf-8').read()
        chars = sorted({c for c in txt if ord(c) > 127})
        out = b''
        for c in chars:
            # pixel fonts (anti-aliased Noto at 1 bit merged into blobs): (file, size, x offset, y offset) for 11 and 16 px
            if lg in PIX:
                (f11, s11, x11, y11), (f16, s16, x16, y16) = PIX[lg]
                r9 = render_pixel(c, f11, s11, 11, x11, y11); r16 = render_pixel(c, f16, s16, 16, x16, y16)
            else:
                r9 = render(c, IDX[lg], 11); r16 = render(c, IDX[lg], 16)
            out += struct.pack('<IBB', ord(c), 12, 16) + b''.join(struct.pack('<H', v) for v in r9) + b''.join(struct.pack('<H', v) for v in r16)
        open(f'{d}/ui_{lg}.fnt', 'wb').write(b'PGUI' + struct.pack('<I', len(chars)) + out)
        print(lg, len(chars), 'glyphs')
if __name__ == '__main__': main(sys.argv[1] if len(sys.argv) > 1 else 'assets/lang')
