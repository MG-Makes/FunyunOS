from PIL import Image, ImageDraw
exec(open('draw_final.py').read().split("s=open")[0])   # the even-limb line brush
import rig_acc as r
r.line=line
O=r.O; RED=r.RED; DK=(150,36,52,255); GOLD=(242,194,48,255)
def pix(d,ox,oy,rows,cols):
    for j,row in enumerate(rows):
        for i,ch in enumerate(row):
            if ch in cols: d.point((ox+i,oy+j),fill=cols[ch])
def stache(d,x,sy1,x1,y1):
    pix(d,x+3,sy1+2,["....##..##....",".####.##.####.","##############","#.####..####.#"],{'#':O})
def bandana(d,x,sy1,x1,y1):
    pix(d,x+1,sy1+1,["rrrrrrrrrrrrrrrr","..rrrrrrrrrrrr..","....rrrrrrrr....","......rrrr......",".......rr......."],{'r':RED})
def scarf(d,x,sy1,x1,y1):
    d.rectangle([x,sy1+1,x1,sy1+3],fill=RED,outline=O)
    d.polygon([(x,sy1+1),(x-6,sy1),(x-8,sy1+4),(x-4,sy1+3),(x,sy1+4)],fill=RED,outline=O)
def tie(d,x,sy1,x1,y1):
    pix(d,x+6,sy1+1,["oooooo",".oooo.","..oo..",".oooo.",".oooo.","..oo.."],{'o':O})
def cart(d,x,sy1,x1,y1):
    d.line([(x+3,sy1+1),(x+8,sy1+2),(x+9,sy1+2),(x+14,sy1+1)],fill=O)
    pix(d,x+6,sy1+2,["oooooo","oggggo","ogoogo","oggggo","oooooo"],{'o':O,'g':GOLD})
F={1:("010","110","010","010","111"),2:("111","001","111","100","111"),3:("111","001","111","001","111"),4:("101","101","111","001","001"),5:("111","100","111","001","111")}
c=Image.new('RGBA',(52*5,52),(122,84,104,255)); d=ImageDraw.Draw(c)
for n,fn in enumerate((stache,bandana,scarf,tie,cart),1):
    r.ACC=fn
    c.alpha_composite(r.front('S',buttons=False).crop((14,34,66,78)),((n-1)*52,8)); d=ImageDraw.Draw(c)
    pix(d,(n-1)*52+24,3,[''.join('#' if v=='1' else '.' for v in row) for row in F[n]],{'#':(242,242,242,255)})
c.resize((c.width*6,c.height*6),Image.NEAREST).convert('RGB').save('accessories.png')
