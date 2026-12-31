import json,sys
from PIL import Image
sys.path.insert(0,'.')
import anim_sheet as A
SET0={1:5,2:0x2f,3:0x41,4:0x2f,5:0x1d,6:0x37,7:0x52}
objs=json.load(open('../assets/levels/scene_objects.json'))
out=[]
for lv in (2,4,5,6):
    m=Image.open(f'../assets/levels/stage{lv}_map.png').convert('RGB')
    spr=A.load_set(SET0[lv],25+lv)
    print(lv,m.size)
    for o in objs[str(lv)]:
        f=o['base']  # first frame of cycle
        if f<len(spr): m.paste(spr[f].convert('RGBA'),(o['x'],o['y']),spr[f].convert('RGBA'))
    xs=[o['x'] for o in objs[str(lv)]]
    x0=max(0,min(xs)-40); out.append(m.crop((x0,0,min(m.width,x0+560),m.height)))
H=sum(i.height for i in out); sh=Image.new('RGB',(560,H))
y=0
for i in out: sh.paste(i,(0,y)); y+=i.height
sh.save('/tmp/ov.png'); print(sh.size)
