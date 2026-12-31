import struct,json,sys,importlib.util
from PIL import Image,ImageDraw,ImageFont
spec=importlib.util.spec_from_file_location('fx4','/home/user/workspace/pg/fx4_extract.py'); fx=importlib.util.module_from_spec(spec); spec.loader.exec_module(fx)
G='/home/user/workspace/game/P&G_SP/'
def load_set(i,pal_idx):
    d=open(G+'FX4.DAT','rb').read(); ind=open(G+'FX4.IND','rb').read()
    offs=struct.unpack('<%dI'%(len(ind)//4),ind); hdr=d.index(b'\x1a')+1
    pal=fx.load_hsv_palette(G+'PEE.HSV',pal_idx)
    p=hdr+offs[i]; cnt=struct.unpack_from('<H',d,p)[0]+1; p+=2; out=[]
    for _ in range(cnt):
        w,h=d[p],d[p+1]; ln=(d[p+2]<<8)|d[p+3]; p+=4
        out.append(fx.sprite_image(fx.decode_sprite(d,p,w,h,ln),w,h,pal)); p+=ln
    return out
def player(level_rec,which):
    ind=open(G+'DATA.IND','rb').read(); offs=struct.unpack('<%dI'%(len(ind)//4),ind)
    d=open(G+'DATA.DAT','rb').read(); s=offs[level_rec]+99+1327*which
    return d[s:s+1327]
st=json.load(open('/home/user/workspace/pg/out/state_blits.json'))
def build(which,setno,rec=1,pal=26,out='sheet.png',scale=2):
    spr=load_set(setno,pal); P=player(rec,which)
    bases=sorted({v[0]['tab'][0] for v in st.values()}|{1267,1252,515+30,104})
    rows=[]
    for k,v in sorted(st.items(),key=lambda kv:int(kv[0])):
        v=v[0]; tb=v['tab'][0]
        nxt=[b for b in bases if b>tb]; n=min(((nxt[0]-tb)//3) if nxt else 8,14)
        if int(k)==15: n=0
        frames=[(P[tb+3*j],struct.unpack('b',P[tb+3*j+1:tb+3*j+2])[0],struct.unpack('b',P[tb+3*j+2:tb+3*j+3])[0]) for j in range(n)]
        rows.append((int(k),frames))
    json.dump({str(k):f for k,f in rows},open(out.replace('.png','.json'),'w'))
    cw=max(i.width for i in spr)+6; ch=max(i.height for i in spr)+6
    f=ImageFont.load_default()
    W=90+14*cw*scale//1; 
    H=sum(1 for _ in rows)*(ch*scale//1+4)
    sheet=Image.new('RGB',(90+14*cw*scale//1+0,H),(50,50,50)); dr=ImageDraw.Draw(sheet)
    y=0
    for k,frames in rows:
        dr.text((4,y+4),f'state {k} (0x{k:02X})',fill=(255,255,0),font=f)
        for j,(fr,xo,yo) in enumerate(frames):
            if fr<len(spr) and not (fr==0 and xo==0 and yo==0 and j==0):
                im=spr[fr].resize((spr[fr].width*scale,spr[fr].height*scale),Image.NEAREST)
                sheet.paste(im,(90+j*cw*scale//1+3,y+3),im)
                dr.text((90+j*cw*scale//1+3,y+ch*scale-10),f'{j}:f{fr}',fill=(0,255,255),font=f)
        y+=ch*scale+4
    sheet.save(out); return len(spr),sheet.size

