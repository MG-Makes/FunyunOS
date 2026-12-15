"""Renders moves4.gif (the new moves, side by side) and sheet4.png (stills)."""
from PIL import Image, ImageDraw, ImageFont
import anim4 as m
O,W,G,CX=m.O,m.W,m.G,m.CX
BG=(122,84,104,255); GROUND=(176,112,62,255); LINE=(120,70,36,255)
WOOD=(150,92,54,255); WOOD_LIT=(190,126,74,255); GLOW=(255,190,104,255)
PW,PH,FLOOR=80,100,90          # panel size and the floor line, in drawn pixels

def scenery(d,kind,step):
    if kind=='door':
        d.rounded_rectangle([16,FLOOR-52,64,FLOOR+6],12,fill=WOOD_LIT,outline=O)
        d.rounded_rectangle([20,FLOOR-48,60,FLOOR+6],9,fill=GLOW,outline=O)
    if kind=='pipe':
        top=FLOOR-m.PIPE
        d.rectangle([21,top+7,59,FLOOR],fill=(78,160,120,255),outline=O)
        d.rectangle([25,top+8,30,FLOOR-1],fill=(150,212,170,255))
        d.rectangle([52,top+8,58,FLOOR-1],fill=(46,108,92,255))
    if kind=='ledge':
        top=FLOOR-m.LEDGE
        d.rounded_rectangle([14,top,66,top+6],2,fill=WOOD,outline=O)
        d.line([(16,top+1),(64,top+1)],fill=WOOD_LIT)
    if kind=='die':
        bottom=FLOOR-m.BLOCK-step.prop; x=20
        d.rounded_rectangle([x,bottom-18,x+18,bottom],3,fill=W,outline=O)
        d.line([(x+2,bottom-2),(x+16,bottom-2)],fill=m.SH)
        for px,py in ((4,4),(9,9),(14,14)):
            d.rectangle([x+px-1,bottom-18+py-1,x+px,bottom-18+py],fill=O)

def foreground(d,kind):
    if kind=='pipe':                     # the lip hides him as he goes down
        top=FLOOR-m.PIPE
        d.rectangle([18,top,62,top+7],fill=(78,160,120,255),outline=O)
        d.rectangle([23,top+1,28,top+6],fill=(150,212,170,255))
        d.rectangle([54,top+1,61,top+6],fill=(46,108,92,255))

def scene(step,kind):
    c=Image.new('RGBA',(PW,PH),BG); d=ImageDraw.Draw(c)
    d.rectangle([0,FLOOR,PW-1,PH-1],fill=GROUND)
    for x in range(0,PW,16): d.line([(x,FLOOR+2),(x,PH-1)],fill=LINE)
    d.line([(0,FLOOR),(PW-1,FLOOR)],fill=O)
    scenery(d,kind,step)
    if step.sprite is not None:
        sp=step.sprite
        if step.tint:                    # walking into the light of the doorway
            solid=sp.getchannel('A')
            sp=Image.blend(sp,Image.new('RGBA',sp.size,GLOW),step.tint); sp.putalpha(solid)
        layer=Image.new('RGBA',(PW,PH))
        layer.paste(sp,(step.dx,FLOOR-G-step.h),sp)
        if step.clip is not None:
            layer.paste((0,0,0,0),(0,FLOOR-step.clip,PW,PH))
        c.alpha_composite(layer)
    d=ImageDraw.Draw(c)
    foreground(d,kind)
    return c

def scene_fx(step,kind):
    """The scene with its sparkles, dust or lines on top."""
    c=scene(step,kind); d=ImageDraw.Draw(c)
    spin=any(step.sprite is s for s in m.SPIN)
    for fx in step.fx:
        # arcs circle the spinning body, speed lines travel with him,
        # sparkles, dust and stars are placed from the floor
        y=FLOOR-G+40-step.h if spin else FLOOR-step.h if fx.__qualname__.startswith('lines_up') else FLOOR
        fx(d,CX+step.dx,y)
    return c

MOVES=m.moves()
SEQ={n:[scene_fx(s,k) for s,t in f for _ in range(t)] for n,f,k in MOVES}
LONG=max(len(s) for s in SEQ.values())

def panel(name,tick,scale):
    s=SEQ[name]; big=s[min(tick,len(s)-1)].resize((PW*scale,PH*scale),Image.NEAREST)
    ImageDraw.Draw(big).text((10,8),name,fill=W,font=ImageFont.load_default(size=22))
    return big

def gif(path,cols=3,scale=4):
    names=[n for n,_,_ in MOVES]; rows=(len(names)+cols-1)//cols; w,h=PW*scale,PH*scale; out=[]
    for t in range(LONG+10):
        g=Image.new('RGBA',(cols*w+(cols-1)*6,rows*h+(rows-1)*6),O)
        for i,n in enumerate(names): g.paste(panel(n,t,scale),((i%cols)*(w+6),(i//cols)*(h+6)))
        out.append(g.convert('RGB'))
    out[0].save(path,save_all=True,append_images=out[1:],duration=40,loop=0)

def stills(frames,kind):
    """Each different picture of a move, once, in order."""
    out=[]; seen=set()
    for s,_ in frames:
        im=scene_fx(s,kind); key=im.tobytes()
        if key not in seen: seen.add(key); out.append(im)
    return out

def sheet(path,scale=3):
    rows=[(n,stills(f,k)) for n,f,k in MOVES]
    cols=max(len(r) for _,r in rows)
    out=Image.new('RGBA',(cols*(PW+2),len(rows)*(PH+2)),O)
    for j,(n,r) in enumerate(rows):
        for i,im in enumerate(r): out.paste(im,(i*(PW+2),j*(PH+2)))
    out=out.resize((out.width*scale,out.height*scale),Image.NEAREST)
    d=ImageDraw.Draw(out)
    for j,(n,_) in enumerate(rows):
        d.text((8,j*(PH+2)*scale+6),n,fill=W,font=ImageFont.load_default(size=20))
    out.convert('RGB').save(path)

gif('moves4.gif'); sheet('sheet4.png')
for n,f,_ in MOVES:
    print('%-14s %2d steps, %2d sprites, %4d ms'%(n,len(f),len({s.sprite.tobytes() for s,_ in f if s.sprite is not None}),40*sum(t for _,t in f)))
