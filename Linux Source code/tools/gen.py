import re,json
exec(open('clean.py').read().split("if __name__")[0])
roots="1750:03da 1750:1da9 1750:234b 1750:2a08 1750:308c 1750:34a7 1750:07f5 1750:1303 1750:1a7f 1750:38ab 1750:3d1d 1750:41ad 1bac:092b 1bac:309b 1bac:0388 1bac:31a2 1bac:1901 1bac:0eea 1bac:1423 1bac:1d93 1bac:2352 1bac:2a43".split()
game={'1000','1054','1750','1bac','2eac'}
seen=set(); st=list(roots); 
while st:
    k=st.pop()
    if k in seen or k not in d or k.split(':')[0] not in game: continue
    seen.add(k)
    for a,b in set(re.findall(r'FUN_([0-9a-f]{4})_([0-9a-f]{4})',d[k])): st.append(f'{a}:{b}')
order=sorted(seen)
body=[]; sigs=[]
for k in order:
    t=clean(d[k]); t=t.split('\n',1)[1]
    t=re.sub(r'\b__cdecl16far\b|\b__cdecl16near\b|\b__stdcall16far\b|\b__stdcall16near\b','',t)
    t=re.sub(r'\*\(undefined2 \*\)&PL8\(','PL16(',t) if False else t
    t=re.sub(r'\*\((?:undefined2|int) \*\)&(OB|PL)8\(([^()]*(?:\([^()]*\))?[^()]*)\)',lambda m:f'{m[1]}16({m[2]})',t)
    t=re.sub(r'\((?:int|undefined2) \*\)\(('+IDX+r') \* 0x5e3 \+ 0x([0-9a-f]+)\)',lambda m:f'&OB16({m[1]},{int(m[2],16)-OB})',t)
    t=re.sub(r'\(int \*\)&OB8\(','(int16_t *)&OB8(',t)
    t=re.sub(r'\bint \*','int16_t *',t)
    t=re.sub(r'G_([0-9A-F]{4})',lambda m:f'DS16(0x{m[1]})',t)
    t=t.replace('FUN_348d_023c','play_sound')
    body.append(f'// ---- {k}\n'+t.strip()+'\n')
    sig=re.search(r'^[^\n]*FUN_[0-9a-f_]+\([^)]*\)',t,re.M)
    if sig: sigs.append(sig.group(0).strip()+';')
hdr='''// Auto-generated from Ghidra decompilation of P&G_SP.EXE (draft, not yet verified).
// Memory model: g_ds is the 64 KB data segment (DS) of the original game.
// Object (enemy) slot i: DS:0x3F86 + i*0x5E3 (1507 bytes); player i: DS:0x3474 + i*0x52F (1327 bytes).
#include <cstdint>
#include <cstring>
typedef unsigned int uint; typedef uint8_t undefined1; typedef uint16_t undefined2; typedef uint32_t undefined4; typedef uint8_t byte; typedef uint16_t word; typedef uint32_t dword;
extern uint8_t g_ds[65536];
void play_sound(int n); // original FUN_348d_023c: Sound Blaster DMA playback of sample n
void sb_stub();
#define DS8(a)  (*(uint8_t*)(g_ds+(a)))
#define DS16(a) (*(int16_t*)(g_ds+(a)))
#define OB8(i,o)  (*(uint8_t*)(g_ds+0x3F86+(i)*0x5E3+(o)))
#define OB16(i,o) (*(int16_t*)(g_ds+0x3F86+(i)*0x5E3+(o)))
#define PL8(i,o)  (*(uint8_t*)(g_ds+0x3474+(i)*0x52F+(o)))
#define PL16(i,o) (*(int16_t*)(g_ds+0x3474+(i)*0x52F+(o)))
'''
open('enemy_ai_raw.cpp','w').write(hdr+'\n// forward declarations\n'+'\n'.join(sorted(set(sigs)))+'\n\n'+'\n'.join(body))
print(len(order),'functions')
