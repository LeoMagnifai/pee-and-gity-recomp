import re,json,sys
d=json.load(open('funcs.json'))
OB=0x3F86; PL=0x3474
IDX=r'(?:[A-Za-z_][A-Za-z_0-9]*|\d+|(?:OB|PL)(?:8|16)\([^()]*\))'
def h(x): return int(x,16)
rules=[]
def add(pat,fn): rules.append((re.compile(pat),fn))
for stride,base,pre in ((0x5e3,OB,'OB'),(0x52f,PL,'PL')):
    s=hex(stride)
    add(r'\(\(undefined1 \*\)&DAT_3d42_([0-9a-f]+)\)\[('+IDX+r') \* '+s+r'\]', lambda m,b=base,p=pre:f'{p}8({m[2]},{h(m[1])-b})')
    add(r'\(\(undefined2 \*\)&DAT_3d42_([0-9a-f]+)\)\[('+IDX+r') \* '+s+r'\]', lambda m,b=base,p=pre:f'{p}16({m[2]},{h(m[1])-b})')
    add(r'\*\(undefined1 \*\)\(('+IDX+r') \* '+s+r' \+ 0x([0-9a-f]+)\)', lambda m,b=base,p=pre:f'{p}8({m[1]},{h(m[2])-b})')
    add(r'\*\((?:int|undefined2|uint) \*\)\(('+IDX+r') \* '+s+r' \+ 0x([0-9a-f]+)\)', lambda m,b=base,p=pre:f'{p}16({m[1]},{h(m[2])-b})')
    add(r'\*\((?:int|undefined2|uint) \*\)\(\(int\)\(undefined2 \*\)&DAT_3d42_([0-9a-f]+) \+ ('+IDX+r') \* '+s+r'\)', lambda m,b=base,p=pre:f'{p}16({m[2]},{h(m[1])-b})')
    add(r'\*\(undefined1 \*\)\(\(int\)\(undefined2 \*\)&DAT_3d42_([0-9a-f]+) \+ ('+IDX+r') \* '+s+r'\)', lambda m,b=base,p=pre:f'{p}8({m[2]},{h(m[1])-b})')
    add(r'\(\(int\)\(undefined2 \*\)&DAT_3d42_([0-9a-f]+) \+ ('+IDX+r') \* '+s+r'\)', lambda m,b=base,p=pre:f'&{p}8({m[2]},{h(m[1])-b})')
def clean(t):
    for _ in range(12):
        old=t
        for p,f in rules: t=p.sub(f,t)
        if t==old: break
    t=re.sub(r'\(undefined1 \*\)&OB8','&OB8',t)
    t=re.sub(r'DAT_3d42_([0-9a-f]{4})',lambda m:f'G_{m[1].upper()}',t)
    t=re.sub(r"'\\x([0-9a-f]{2})'",lambda m:'0x'+m[1],t)
    t=re.sub(r"'\\0'",'0',t); t=re.sub(r"'\\t'",'9',t); t=re.sub(r"'\\f'",'12',t); t=re.sub(r"'\\r'",'13',t)
    t=re.sub(r"'\\n'",'10',t)
    return t
if __name__=='__main__':
    for k in sys.argv[1:]: print(clean(d[k]))
