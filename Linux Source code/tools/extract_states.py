import re,json
exec(open('out/trace_draw.py').read().split("if __name__")[0])
BLIT=bytes([0x9a,0x57,0x02,0x47,0x20])
rows={}
for st in range(42):
    if tbl[st]==0x37F4: continue
    s=walk(tbl[st])
    L=[at(x) for x in s]
    res=[]; last=0
    for k,i in enumerate(L):
        if i.bytes[:5]==BLIT or i.mnemonic=='lcall' and i.op_str=='0x2047, 0x257':
            win=L[last:k]; last=k+1
            # frames: find `add bx, ax` followed by mov al, es:[bx+M]
            ctr=[];tab=[];extra=[]
            for j,w in enumerate(win):
                m=re.match(r'mov al, byte ptr es:\[bx \+ (0x[0-9a-f]+|\d+)\]',w.mnemonic+' '+w.op_str)
                m2=re.match(r'mov al, byte ptr es:\[bx\]',w.mnemonic+' '+w.op_str)
                if m or m2:
                    n=int(m[1],0) if m else 0
                    nxt=' ; '.join(x.mnemonic+' '+x.op_str for x in win[j+1:j+4])
                    prv=win[j-1].mnemonic+' '+win[j-1].op_str if j else ''
                    if 'mov dx, 3' in nxt: ctr.append(n)
                    elif prv.startswith('add bx, ax'): tab.append(n)
                    else: extra.append(n)
            slot=[ (w.mnemonic+' '+w.op_str) for w in win if w.mnemonic in('inc',) ]
            xs=[w for w in win if 'add ax, 0x' in w.mnemonic+' '+w.op_str]
            res.append(dict(ctr=ctr,tab=tab,other=extra,slot_inc=len(slot),
                            x_adj=[w.op_str for w in win if w.mnemonic=='add' and w.op_str.startswith('ax, 0x')][:3]))
    rows[st]=res
    print(st, hex(st), f'-> {tbl[st]:04X}', res)
json.dump(rows,open('out/state_blits.json','w'))
