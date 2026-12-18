from PIL import Image, ImageDraw
from math import sin, cos, pi, radians
import anim as a, anim2 as b
O,W,SH,SCR,RED,G,CX,FAR,SIDE,PINK=a.O,a.W,a.SH,a.SCR,a.RED,a.G,a.CX,b.FAR,b.SIDE,b.PINK
DEEP=(150,150,176,255)

# hands: plain balls, lit from the top left
def glove(d,x,y,side=1,wave=False,fill=W):
    x,y=int(round(x)),int(round(y)); far=fill!=W
    d.ellipse([x-4,y-4,x+4,y+4],fill=DEEP if far else SH,outline=O)
    d.ellipse([x-3,y-3,x+2,y+2],fill=SH if far else W)
a.glove=glove; b.glove=glove

def shoe(im,x,ground,ang,fill=W):
    """A shoe whose lowest pixel sits exactly on 'ground', whatever its angle."""
    t=a.new(); b.shoe(t,40,40,ang,fill)
    t=t.crop(t.getbbox()); t=t.resize((round(t.width*.85),round(t.height*.85)),Image.NEAREST)
    full=a.new(); full.paste(t,(int(round(x-t.width*.38)),20),t); t=full
    box=t.getbbox()
    im.alpha_composite(t,(0,0) if not box else (0,0),(0,0)) if False else None
    moved=a.new(); moved.paste(t,(0,int(round(ground))-(box[3]-1)),t)
    im.alpha_composite(moved)

def head(x,top,eyes='normal',capdy=0,bh=18):
    """Turned a little and slimmer: 3 px of side, 13 px of front."""
    im=a.new(); d=ImageDraw.Draw(im)
    d.rounded_rectangle([x-3,top,x+8,top+bh],3,fill=SIDE,outline=O)
    d.rounded_rectangle([x,top,x+13,top+bh],3,fill=a.SHELL,outline=O)
    d.rounded_rectangle([x+2,top+3,x+12,top+13],2,fill=SCR)
    ey=top+5
    for e in (x+4,x+9):
        if eyes=='speed':
            for dx,dy in ((0,0),(1,1),(0,2)): d.rectangle([e+dx-1,ey+dy,e+dx,ey+dy],fill=W)
        elif eyes=='blink': d.line([(e-1,ey+2),(e+1,ey+2)],fill=W)
        else:
            d.rectangle([e-1,ey,e+1,ey+3],fill=W); d.line([(e+1,ey+1),(e+1,ey+2)],fill=O)
    for bx in (x+3,x+10): d.rectangle([bx,top+9,bx+1,top+10],fill=PINK)
    cx=x-3; c=a.new(); a.ns['cap'](c,cx+3.5,top+3.5,1)
    def p(px,py,col): c.putpixel((cx+px-18,top+py-18),col)
    for px in (20,21,22): p(px,17,RED); p(px,16,O)
    p(19,17,O)
    for px,py in ((21,17),(22,17),(22,18)): p(px,py,a.BADGE)
    im.alpha_composite(c,(0,capdy))
    return im

def shadow(d,x=CX,w=13): d.ellipse([x-w,G-1,x+w,G+1],fill=(40,20,34,110))

LEG=10
def stride(p,run):
    keys=b.RUN if run else b.WALK
    q=(p%.5)*2
    # one gentle pixel up and down, so running into the fast run stays level
    bob=round(b.track(q,[(0,0),(.25,-1),(.65,0),(.85,1)] if run else [(0,0),(.25,-1),(.6,0),(.8,0)])[0])
    hip=G-LEG-bob; top=hip-18; x=CX-5
    im=a.new(); d=ImageDraw.Draw(im); shadow(d)
    def leg(ph,hx,col,fill):
        fx,lift,ang=b.track(ph,keys)
        if not run: lift=lift*.8
        ankle=(round(hx+fx),round(G-4-lift))
        b.limb(d,(hx,hip-1),ankle,6.4 if run else 5.6,1,col); shoe(im,ankle[0],G-lift,ang,fill)
    def arm(ph,sx,col,fill):
        s=cos(2*pi*ph); sy=top+14
        if run: hand=(round(sx+s*11),round(sy+4-max(0,s)*3-max(0,-s)*5)); b.limb(d,(sx,sy),hand,6.5,-1,col)
        else:   hand=(round(sx+s*6),round(sy+5-abs(s)*2));               b.limb(d,(sx,sy),hand,4,-1,col)
        glove(d,*hand,fill=fill)
    arm(p,x+11,FAR,SH); leg(p+.5,x+8,FAR,SH); leg(p,x+3,O,W)
    body=head(x,top)
    if run: body=b.lean(body,top,18,2)
    im.alpha_composite(body); d=ImageDraw.Draw(im)
    arm(p+.5,x,O,W)
    if run and (p%.5)<.17:
        k=(p%.5)/.17
        a.puff(d,round(CX-11-k*8),G-2,round(3-k*2)); a.puff(d,round(CX-16-k*9),G-4,round(2-k*2))
    return im

def crescent(im,cx,cy,rx,ry,turn):
    """A spinning smear: thick on one side, gone on the other. No feet."""
    ox,oy=cos(turn),sin(turn)
    def inside(px,py):
        u,v=px-cx,py-cy; out=(u/rx)**2+(v/ry)**2
        if out>1: return None
        iu,iv=u+ox*4.5,v+oy*2.6
        if (iu/(rx-2))**2+(iv/(ry-1.2))**2<=1: return None
        if .5<=out<=.76: return RED
        return SH if u*ox+v*oy<0 else W
    b.blob(im,inside,(int(cx-rx)-1,int(cy-ry)-1,int(cx+rx)+1,int(cy+ry)+1),{})

def fast(n):
    im=a.new(); d=ImageDraw.Draw(im); top=G-LEG-18; x=CX-3
    shadow(d,CX+1,15)
    for k,y in enumerate((top+4,top+11)):
        off=(n*5+k*7)%12; d.line([(x-24-off,y),(x-15-off,y)],fill=W)
    b.limb(d,(x+10,top+13),(x-11,top+9),11,-1,FAR); glove(d,x-12,top+8,fill=SH)
    crescent(im,CX+1,G-8,14,8,pi/2+n*pi/2)
    d=ImageDraw.Draw(im)
    im.alpha_composite(b.lean(head(x,top,'speed'),top,18,4)); d=ImageDraw.Draw(im)
    b.limb(d,(x,top+13),(x-15,top+15),7.6,-1); glove(d,x-16,top+15)
    return im

# skid: feet shoved out ahead, body tipped back, both arms flung out behind
def skid(lean,drop,toe,hands,dust,eyes):
    im=a.new(); d=ImageDraw.Draw(im); hip=G-LEG+drop; top=hip-18; x=CX-7+lean
    shadow(d,CX+3,16)
    (fx,fy),(nx,ny)=hands
    b.limb(d,(x+9,top+13),(x+fx,top+fy),1,-1,FAR); glove(d,x+fx,top+fy,fill=SH)
    for hx,foot,col,fill in ((x+9,CX+13,FAR,SH),(x+4,CX+6,O,W)):
        b.limb(d,(hx,hip-1),(foot-3,G-5),6,1,col); shoe(im,foot,G,toe,fill)
    d=ImageDraw.Draw(im)
    body=head(x,top,eyes)
    body=b.lean(body,top,18,lean)
    im.alpha_composite(body); d=ImageDraw.Draw(im)
    b.limb(d,(x+lean//2,top+13),(x+nx,top+ny),1,-1); glove(d,x+nx,top+ny)
    for i in range(dust): a.puff(d,CX+22+i*4,G-2-i*2,3-i)
    return im
def stop(k):
    if k==0: return skid(-3,1,24,((-10,7),(-16,13)),2,'normal')
    if k==1: return skid(-4,2,32,((-11,6),(-17,12)),3,'blink')
    if k==2: return skid(-1,0,8,((-7,12),(-11,16)),1,'normal')
    return a.standing()

WALKF=[(stride(n/12,False),2) for n in range(12)]
RUNF=[(stride(n/12,True),1) for n in range(12)]
FASTF=[(fast(n),1) for n in range(4)]
STOPF=[(stop(0),4),(stop(1),6),(stop(2),3),(stop(3),17)]
def rebuild():
    base=dict(b.rebuild())
    base.update({'Walk':WALKF,'Run':RUNF,'Fast run':FASTF,'Stop':STOPF})
    return list(base.items())
