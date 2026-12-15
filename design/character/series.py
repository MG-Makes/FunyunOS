from PIL import Image, ImageDraw
exec(open('draw_final.py').read().split("s=open")[0])   # the even-limb line brush
import rig_series as r
r.line=line
F={1:("010","110","010","010","111"),2:("111","001","111","100","111"),3:("111","001","111","001","111")}
c=Image.new('RGBA',(52*3,52),(122,84,104,255)); d=ImageDraw.Draw(c)
for n,inset in ((1,0),(2,1),(3,2)):
    r.IN=inset
    c.alpha_composite(r.front('S',buttons=False).crop((14,34,66,78)),((n-1)*52,8))
    d=ImageDraw.Draw(c)
    for y,row in enumerate(F[n]):
        for x,v in enumerate(row):
            if v=='1': d.point(((n-1)*52+24+x,3+y),fill=(242,242,242,255))
c.resize((c.width*8,c.height*8),Image.NEAREST).convert('RGB').save('bowtie_series.png')
