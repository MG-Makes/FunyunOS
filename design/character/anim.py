from PIL import Image, ImageDraw
from math import sin, cos, pi
import rig_acc as r
O,W,SH,SCR,RED,G,CX=r.O,r.W,r.SH,r.SCR,r.RED,r.G,r.CX
# The colours you can change in the game each get their own value here, one
# step away from the ones they look like, so make_character.py can tell them
# apart: the shell and its shade, and the cap's badge. The cap itself is RED and DK.
SHELL=(242,242,243,255); SHELL_SH=(190,190,205,255); BADGE=(242,242,244,255)
DK=(150,36,52,255); DUST=(226,206,190,255); LEG=7; S=0.6; R=3
src=open('rig_acc.py').read()
exec(src[src.index('def shell_part('):src.index('def front(')].replace("'S':9,","'S':10,"),r.__dict__)
cap_src=open('cap_final2.py').read()
ns={'r':r,'Image':Image}
exec(cap_src[cap_src.index('def cap('):cap_src.index("c=Image.new('RGBA',(52*2")] if "def cap(" in cap_src[:cap_src.index("c=Image.new('RGBA',(52*2")] else "",ns)
if 'cap' not in ns:
    a=open('cap.py').read()
    body=cap_src[cap_src.index('def cap('):]
    body=body[:body.index("\nc=Image.new")]
    exec(body,ns)

def new(): return Image.new('RGBA',(80,80),(0,0,0,0))
def line(d,pts):
    for (x0,y0),(x1,y1) in zip(pts,pts[1:]):
        n=max(abs(x1-x0),abs(y1-y0),1)
        for i in range(n+1):
            x=round(x0+(x1-x0)*i/n); y=round(y0+(y1-y0)*i/n)
            d.rectangle([x,y,x+1,y+1],fill=O)

def head(x,top,bw=17,bh=18,eyes='normal',capdy=0):
    r.ACC=lambda *a:None
    im=r.shell_part(x,top,bw,bh,SHELL,'S',False,False)
    d=ImageDraw.Draw(im)
    # shade on the right and bottom edges, as on the back view
    d.line([(x+bw-1,top+3),(x+bw-1,top+bh-3)],fill=SHELL_SH)
    d.line([(x+3,top+bh-1),(x+bw-3,top+bh-1)],fill=SHELL_SH)
    sx0,sx1,sy0=x+3,x+bw-3,top+3; mid=(sx0+sx1)//2; ex=(mid-3,mid+2); ey=sy0+2
    if eyes!='normal':
        d.rectangle([ex[0],ey,ex[1]+2,ey+3],fill=SCR)
        for e in ex:
            if eyes=='blink': d.line([(e,ey+2),(e+2,ey+2)],fill=W)
            if eyes=='happy': d.line([(e,ey+2),(e+1,ey+1),(e+2,ey+2)],fill=W)
            if eyes=='speed':
                for dx,dy in ((0,0),(1,1),(0,2)): d.rectangle([e+dx,ey+dy,e+dx+1,ey+dy],fill=W)
    if eyes=='heart':
        # nudge the cheeks down a row so they don't run into the hearts
        sy1=top+3+10
        for bx in (sx0+1,sx1-2):
            d.rectangle([bx,sy1-4,bx+1,sy1-3],fill=SCR); d.rectangle([bx,sy1-3,bx+1,sy1-2],fill=r.PINK)
        for hx in (x+4,x+10):
            for j,row in enumerate(('.#.#.','#####','.###.','..#..')):
                for i,ch in enumerate(row):
                    if ch=='#': d.point((hx+i,ey+j),fill=(255,106,154,255))
    # the approved cap: shaved crown, the added top line and the three-pixel badge
    c=new(); ns['cap'](c,x+3.5,top+3.5,1)
    def p(px,py,col): c.putpixel((x+px-18,top+py-18),col)
    for px in (20,21,22): p(px,17,RED); p(px,16,O)
    p(19,17,O)
    for px,py in ((21,17),(22,17),(22,18)): p(px,py,BADGE)
    im.alpha_composite(c,(0,capdy))
    return im

def shoe(d,x,y,f,fill=W): r.shoe(d,x,y,f,S,fill)
def glove(d,x,y,side=1,wave=False): r.glove(d,x,y,R,side,wave)
def puff(d,x,y,s):
    if s>0: d.ellipse([x-s,y-s,x+s,y+s],fill=DUST,outline=O if s>2 else None)

def standing(eyes='normal',bob=0,wave=0,capdy=0):
    im=new(); d=ImageDraw.Draw(im); bottom=G-LEG-1+bob; top=bottom-18; x=CX-8
    for k in (-1,1):
        line(d,[(CX+k*4,bottom),(CX+k*5,G-3)]); shoe(d,CX+k*5,G,k)
    lh=(x-4,bottom+bob)
    line(d,[(x+1,top+13),(x-5,top+15),(lh[0],lh[1]-2)])
    if wave==0: rp=[(x+16,top+13),(x+22,top+15),(x+21,bottom-2)]; rh=(x+21,bottom)
    elif wave==1: rp=[(x+16,top+12),(x+23,top+11),(x+24,top+7)]; rh=(x+24,top+5)
    else: rp=[(x+16,top+12),(x+22,top+11),(x+22,top+6)]; rh=(x+22,top+4)
    line(d,rp)
    im.alpha_composite(head(x,top,eyes=eyes,capdy=capdy)); d=ImageDraw.Draw(im)
    glove(d,*lh,-1); glove(d,*rh,1,wave>0)
    return im

def run(t):
    im=new(); d=ImageDraw.Draw(im); bob=round(abs(sin(2*pi*t))*2); hip=G-LEG-1-bob; top=hip-18; x=CX-7
    def leg(ph,fill,hx):
        fx=CX+round(8*cos(2*pi*ph))-1; lift=max(0,-sin(2*pi*ph))*6; ay=round(G-3-lift)
        line(d,[(hx,hip-1),((hx+fx)//2+2,(hip+ay)//2),(fx,ay)]); shoe(d,fx,ay+2,1,fill)
    def arm(ph,sx):
        a=cos(2*pi*ph); sy=top+14; hx=sx+round(a*9); hy=sy+round((1-abs(a))*3)
        line(d,[(sx,sy),((sx+hx)//2,sy+3),(hx,hy)]); glove(d,hx,hy,1)
    arm(t,x+15); leg(t+.5,SH,CX+2); leg(t,W,CX-4)
    im.alpha_composite(head(x,top,capdy=-1 if bob>1 else 0)); d=ImageDraw.Draw(im)
    arm(t+.5,x+1)
    return im

def fast(n):
    im=new(); d=ImageDraw.Draw(im); top=G-LEG-1-18-(n%2); x=CX-5
    for k,y in enumerate((top+6,top+13,top+20)):
        off=(n*5+k*7)%12; d.line([(x-18-off,y),(x-11-off,y)],fill=W)
    line(d,[(x+14,top+13),(x+6,top+17),(x-7,top+14)]); glove(d,x-8,top+13,1)
    # the legs as a wheel of shoes
    cx,cy=CX+1,G-5
    d.ellipse([cx-12,cy-6,cx+12,cy+5],fill=SH,outline=O)
    d.ellipse([cx-6,cy-3,cx+6,cy+2],fill=(122,84,104,255),outline=O)
    for k in range(3):
        a=2*pi*(n/12+k/3); px=cx+round(9*cos(a)); py=cy+round(4*sin(a))
        d.ellipse([px-4,py-2,px+4,py+2],fill=W,outline=O); d.line([(px-1,py-1),(px+1,py-1)],fill=RED)
    im.alpha_composite(head(x,top,eyes='speed',capdy=0)); d=ImageDraw.Draw(im)
    line(d,[(x+2,top+13),(x-4,top+17),(x-11,top+19)]); glove(d,x-12,top+19,1)
    return im

def stop(k):
    im=new(); d=ImageDraw.Draw(im)
    lean,fwd,bob,eyes=[(-3,10,1,'blink'),(-4,11,2,'blink'),(2,7,-1,'happy'),(0,5,0,'normal')][k]
    hip=G-LEG-1+bob; top=hip-18; x=CX-8+lean
    for hx,fx,fill in ((x+11,CX+fwd,SH),(x+5,CX+fwd-9 if k<2 else CX-5,W)):
        line(d,[(hx,hip-1),(fx,G-3)]); shoe(d,fx,G if k>1 or fill==W else G-2,1,fill)
    line(d,[(x+15,top+13),(x+22,top+9),(x+23,top+5)])
    im.alpha_composite(head(x,top,eyes=eyes,capdy=(-2,-3,1,0)[k])); d=ImageDraw.Draw(im)
    line(d,[(x+1,top+13),(x-5,top+9),(x-6,top+5)])
    glove(d,x+23,top+3,1,True); glove(d,x-6,top+3,-1,True)
    if k<3:
        for i in range(3): puff(d,CX+fwd+10+i*4,G-2-i*(k+1),3-k-i//2)
    return im

def air(height,bw,bh,legs,arms,eyes='normal',capdy=0,dust=0):
    im=new(); d=ImageDraw.Draw(im)
    bottom=G-legs-1-height; top=bottom-bh; x=CX-bw//2
    foot=G-height
    tuck=height>8 and legs<6
    for k in (-1,1):
        knee=(CX+k*(8 if tuck or legs<5 else 5),(bottom+foot)//2)
        line(d,[(CX+k*4,bottom),knee,(CX+k*5,foot-3)]); shoe(d,CX+k*5,foot,k)
    hands={'down':(6,bh-1),'back':(7,bh-5),'up':(7,0),'out':(9,bh-9)}[arms]
    ends=[(x-hands[0],top+hands[1]),(x+bw+hands[0],top+hands[1])]
    for k,(hx,hy) in zip((-1,1),ends):
        sx=x+1 if k<0 else x+bw-1
        line(d,[(sx,top+bh-5),((sx+hx)//2+k*2,(top+bh-5+hy)//2+1),(hx,hy)])
    im.alpha_composite(head(x,top,bw,bh,eyes,capdy)); d=ImageDraw.Draw(im)
    for k,(hx,hy) in zip((-1,1),ends): glove(d,hx,hy-(2 if arms=='up' else 0),k,arms=='up')
    if dust:
        for k in (-1,1):
            puff(d,CX+k*(16+(3-dust)*3),G-2,dust); puff(d,CX+k*(21+(3-dust)*3),G-3,dust-1)
    return im

# (image, ticks of 40 ms)
IDLE=[(standing(),20),(standing(bob=1),10),(standing(),10),(standing(eyes='blink'),3),(standing(),9),
      (standing(wave=1),5),(standing(eyes='happy',wave=2),5),(standing(eyes='happy',wave=1),5),(standing(eyes='happy',wave=2),5),(standing(),8)]
RUN=[(run(n/8),2) for n in range(8)]
FAST=[(fast(n),2) for n in range(4)]
STOP=[(stop(0),3),(stop(1),4),(stop(2),3),(stop(3),20)]
JUMP=[(standing(),8),(air(0,19,15,4,'back'),3),(air(5,15,20,9,'up'),3),(air(12,16,19,8,'up'),3),
      (air(17,17,18,4,'out','happy',-1),7),(air(14,17,18,6,'up','normal',-3),3),(air(8,16,19,8,'up','normal',-4),3),(air(2,16,19,8,'up','normal',-4),2),(standing(),8)]
LAND=[(air(8,16,19,8,'up','normal',-4),4),(air(0,21,14,3,'out','blink',1,3),3),(air(0,19,16,5,'out','blink',0,2),3),
      (air(0,16,19,8,'back','happy',-2,1),3),(standing(eyes='happy'),4),(standing(),7)]
ANIMS=[('Idle',IDLE),('Run',RUN),('Fast run',FAST),('Stop',STOP),('Jump',JUMP),('Land',LAND)]
