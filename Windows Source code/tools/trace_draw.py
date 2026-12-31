import struct,sys,re
from capstone import *
b=open('P-G_SP.EXE','rb').read(); img=b[7168:]
def lin(seg,off): return seg*16+off-0x10000
md=Cs(CS_ARCH_X86,CS_MODE_16); md.detail=False
SEG=0x2260; LO=0x1D94; HI=0x3860
a=lin(SEG,LO)
ins={}
# disassemble on demand, linear from each address (so overlapping tables don't hurt)
def at(addr):
    if addr in ins: return ins[addr]
    for i in md.disasm(img[lin(SEG,addr):lin(SEG,addr)+16],addr):
        ins[addr]=i; return i
    return None
tbl=struct.unpack('<42H',img[lin(SEG,0x1F39):lin(SEG,0x1F39)+84])
def simplify(seq):
    # seq: list of (addr,mn,op); compress player-struct boilerplate
    out=[];i=0
    pat=['mov al, byte ptr [bp + 6]','cwde ','mov dx, 0x52f','mul dx','mov bx, ax','add bx, 0x3474','push ds','pop es']
    while i<len(seq):
        if i+8<len(seq) and all((seq[i+k][1]+' '+seq[i+k][2]).strip()==pat[k].strip() for k in range(8)):
            m,o=seq[i+8][1],seq[i+8][2]
            o=re.sub(r'es:\[bx \+ (0x[0-9a-f]+)\]',lambda mm:f'P[{int(mm[1],16)}]',o)
            o=re.sub(r'es:\[bx\]','P[0]',o)
            out.append(f'{m} {o}'); i+=9; continue
        out.append((seq[i][1]+' '+seq[i][2]).strip()); i+=1
    return out
def walk(start,limit=400):
    seen=set(); stack=[start]; blits=[]; order=[]
    while stack:
        ad=stack.pop()
        while ad not in seen and LO<=ad<HI:
            i=at(ad)
            if not i: break
            seen.add(ad); order.append(ad)
            m=i.mnemonic
            if m=='ret' or m=='retf': break
            if m=='jmp':
                if i.op_str.startswith('0x'): ad=int(i.op_str,16); continue
                break
            if m.startswith('j') :
                try: stack.append(int(i.op_str,16))
                except: pass
            ad+=i.size
    return sorted(seen)
if __name__=='__main__':
    for st in range(42):
        s=walk(tbl[st]); 
        print(f'=== state {st} (0x{st:02X}) -> {tbl[st]:04X}, {len(s)} instr')
        seq=[(a_,at(a_).mnemonic,at(a_).op_str) for a_ in s]
        # find blit calls
        for k,(a_,m,o) in enumerate(seq):
            if m=='lcall' or (m=='call' and False): pass
        txt=[(a_,at(a_)) for a_ in s]
        cnt=0
        for a_,i in txt:
            if i.bytes[:1]==b'\x9a' and i.bytes[1:5]==bytes([0x44,0x02,0xe2,0x20]): cnt+=1
        print('   blit calls:',cnt)
