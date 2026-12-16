"""Teeter at the end of the desk: a wobble, then a panic. Facing right, over the drop.

Run `python3 teeter.py` here to make teeter.gif and teeter_sheet.png.
"""
from PIL import Image, ImageDraw, ImageFont
import anim as a, anim2 as b, anim3 as c

O,W,SH,SCR,RED,G,CX,FAR,PINK=c.O,c.W,c.SH,c.SCR,c.RED,c.G,c.CX,c.FAR,c.PINK
EDGE=CX+7          # the desk stops here

def face(d,x,top,kind):
    """Draw over the side-view screen: just eyes and blush."""
    d.rectangle([x+3,top+5,x+11,top+12],fill=SCR)
    y0,y1=(7,9) if kind=='worried' else (5,8)                     # wide eyes in a panic
    for e in (x+4,x+9):
        d.rectangle([e-1,top+y0,e+1,top+y1],fill=W); d.point((e+1,top+y1-1),fill=O)
    for bx in (x+2,x+11): d.point((bx,top+10),fill=PINK)

def pose(lean,drop,back,front,near,far,kind,capdy=0,sweat=None,heel=(0,0),shift=0,knee=None):
    """back: x of the planted foot. front: (x, height, angle) of the other one.
    near, far: each hand, from the body's top left corner."""
    im=a.new(); d=ImageDraw.Draw(im)
    hip=G-c.LEG+drop; top=hip-18; x=CX-7+lean+shift
    body_x=CX-7+lean//2+shift
    def arm(sx,hand,col,fill):
        hx,hy=body_x+lean//2+hand[0],top+hand[1]
        b.limb(d,(sx,top+13),(hx,hy),6.5,-1,col); c.glove(d,hx,hy,fill=fill)
    arm(x+11,far,FAR,SH)
    fx,lift,ang=front
    if knee: a.line(d,[(x+8,hip-1),(CX+knee[0],G-knee[1]),(fx-2,G-4-lift)])   # knee placed by hand
    else: b.limb(d,(x+8,hip-1),(fx-2,G-4-lift),6.4,1,FAR if lift==0 else O)
    c.shoe(im,fx,G-lift,ang,SH if lift==0 else W)
    up,tilt=heel
    b.limb(d,(x+3,hip-1),(back,G-4-up),6.4,1,O); c.shoe(im,back,G-up,tilt)
    body=c.head(x,top,'normal',capdy); face(ImageDraw.Draw(body),x,top,kind)
    body=b.lean(body,top,18,lean) if lean else body
    im.alpha_composite(body); d=ImageDraw.Draw(im)
    arm(x,near,O,W)
    if sweat:
        for sx,sy in sweat:
            d.line([(CX+sx,top+sy-2),(CX+sx,top+sy-1)],fill=(150,210,255,255))
            d.rectangle([CX+sx-1,top+sy,CX+sx+1,top+sy+1],fill=(150,210,255,255))
    return im

# 1. Wobble: front foot over the edge, rocking forward and back, arms rowing.
def wobble():
    step=(CX+8,0,-12)
    return [
        pose( 1,0,CX-5,step,(-8,12),(22,13),'worried',0),
        pose( 4,1,CX-9,step,(-9,0), (23,7), 'worried',-1,heel=(5,-35)),   # tipping over
        pose( 2,0,CX-7,step,(-11,7),(21,1), 'worried',0, heel=(2,-18)),
        pose(-2,0,CX-4,step,(-6,17),(22,16),'worried',0),                 # catching himself
    ]

# 2. Panic: tipped forward with his weight right over the edge. The front foot
# stays put with its knee bent forward, the back foot kicks up behind, arms windmilling.
def panic():
    near=((-10,-2),(-13,3),(-9,19),(-7,0))
    far =((23,3), (26,13),(21,19),(27,9))
    out=[]
    for n in range(4):
        kick=(CX-13-(n%2),8+(n%2)*3,-35-(n%2)*10)
        out.append(pose(6,-3+n%2,kick[0],(CX+8,0,-12),near[n],far[n],'panic',-2-(n%2),
                        sweat=[(-12,-5),(24,-6)] if n%2==0 else [(-16,1),(27,0)],
                        heel=(kick[1],kick[2]),shift=2,knee=(16,8)))
    return out

WOBBLE,PANIC=wobble(),panic()

def panel(im,scale,label=None):
    p=Image.new('RGBA',(72,56),(255,238,208,255)); d=ImageDraw.Draw(p)
    floor=G-22
    d.rectangle([0,floor,EDGE-4,55],fill=(196,140,86,255))
    d.line([(0,floor),(EDGE-4,floor),(EDGE-4,55)],fill=O)
    p.alpha_composite(im.crop((4,22,76,78)),(0,0))
    big=p.resize((72*scale,56*scale),Image.NEAREST)
    if label: ImageDraw.Draw(big).text((8,6),label,fill=O,font=ImageFont.load_default(size=22))
    return big

if __name__=='__main__':
    scale=6
    seq=[(f,'Wobble') for _ in range(3) for f in WOBBLE for _ in range(3)] \
       +[(f,'Panic') for _ in range(5) for f in PANIC for _ in range(2)]
    frames=[panel(f,scale,n).convert('RGB') for f,n in seq]
    frames[0].save('teeter.gif',save_all=True,append_images=frames[1:],duration=40,loop=0)
    sheet=Image.new('RGBA',(4*72*4+18,2*56*4+6),O)
    for row,(name,fr) in enumerate((('Wobble',WOBBLE),('Panic',PANIC))):
        for i,f in enumerate(fr):
            sheet.paste(panel(f,4,name+' '+str(i+1)),(i*(72*4+6),row*(56*4+6)))
    sheet.convert('RGB').save('teeter_sheet.png')
