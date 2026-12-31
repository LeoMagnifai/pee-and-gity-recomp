import sys,importlib.util
from PIL import Image,ImageDraw
sys.path.insert(0,'.')
import anim_sheet as A
SETS={1:[(0,5),(1,14)],2:[(0,0x2f)],3:[(0,0x41)],4:[(0,0x2f)],5:[(0,0x1d)],6:[(0,0x37)],7:[(0,0x52),(1,0x53)]}
rows=[]
for lv,l in SETS.items():
    for slot,s in l:
        spr=A.load_set(s,25+lv); rows.append((lv,slot,s,spr))
W=1200; y=0; H=0
for r in rows: H+=max(i.height for i in r[3])+22
sheet=Image.new('RGB',(W,H),(60,60,60)); dr=ImageDraw.Draw(sheet)
for lv,slot,s,spr in rows:
    dr.text((4,y+2),f'level {lv} slot {slot} set {s} ({len(spr)} frames)',fill=(255,255,0))
    x=4
    for i,im in enumerate(spr):
        sheet.paste(im.convert('RGB'),(x,y+16)); dr.text((x,y+16+im.height),str(i),fill=(0,255,255)); x+=im.width+6
        if x>W-60: break
    y+=max(i.height for i in spr)+22
sheet.save('../assets/scene_slot0_sets.png'); print(sheet.size)
