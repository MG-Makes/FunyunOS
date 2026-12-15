from PIL import Image, ImageDraw
exec(open('draw_final.py').read().split("s=open")[0])   # the even-limb line brush
import rig_acc as r
r.line=line; r.ACC=lambda *a:None
W=(242,242,242,255)
def make(screen,body):
    r.SIZES['S']=(17,body,7,0.6,3)
    src=open('rig_acc.py').read()
    a=src.index('def shell_part('); b=src.index('def front(')
    exec(src[a:b].replace("'S':9,","'S':%d,"%screen),r.__dict__)
    return r.front('S',buttons=False).crop((14,34,66,78))
c=Image.new('RGBA',(52*3,52),(122,84,104,255)); d=ImageDraw.Draw(c)
F={1:("010","110","010","010","111"),2:("111","001","111","100","111"),3:("111","001","111","001","111")}
for n,(s,b) in enumerate([(9,19),(10,18),(11,17)],1):
    c.alpha_composite(make(s,b),((n-1)*52,8)); d=ImageDraw.Draw(c)
    for y,row in enumerate(F[n]):
        for x,v in enumerate(row):
            if v=='1': d.point(((n-1)*52+24+x,3+y),fill=W)
c.resize((c.width*8,c.height*8),Image.NEAREST).convert('RGB').save('screen_sizes.png')
