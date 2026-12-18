"""Preview drawings for the moves that are still missing.

A sprite is an 80x80 picture with the feet on row G, like the other anim files.
A move is a list of (Step, ticks of 40 ms). A Step says which sprite to show,
where it is, and how much of it is hidden, so the sprites stay separate from
the doors, pipes and blocks around them.
"""
from collections import namedtuple
from PIL import Image, ImageDraw
import anim as a, anim2 as b, anim3 as c

O,W,SH,SCR,RED,G,CX=a.O,a.W,a.SH,a.SCR,a.RED,a.G,a.CX
FAR,DEEP=b.FAR,c.DEEP
GOLD=(255,214,110,255)

# dx: sideways from the panel middle. h: pixels the feet are above the floor.
# clip: hide everything below this many pixels above the floor.
# tint: 0 to 1, how far into the warm light of a doorway.
# prop: how far a die block is bumped up.
Step=namedtuple('Step','sprite dx h clip tint fx prop',defaults=(0,0,None,0,(),0))

# ---- parts -----------------------------------------------------------------

def bare(x,top,bw=17,bh=18,eyes='normal'):
    return a.head(x,top,bw,bh,eyes,capdy=80)          # the cap lands off the picture

def cap_layer(x,top):
    """The approved cap on its own, so it can leave the head."""
    im=a.new(); a.ns['cap'](im,x+3.5,top+3.5,1)
    def p(px,py,col): im.putpixel((x+px-18,top+py-18),col)
    for px in (20,21,22): p(px,17,RED); p(px,16,O)
    p(19,17,O)
    for px,py in ((21,17),(22,17),(22,18)): p(px,py,a.BADGE)
    return im

def shift(im,dx,dy):
    out=a.new(); out.paste(im,(dx,dy),im); return out

def put_cap(im,x,top,dx=0,dy=0): im.alpha_composite(shift(cap_layer(x,top),dx,dy))

def arm(d,pts): a.line(d,pts)
def glove(d,x,y,side=1): a.glove(d,x,y,3,side)

def front(bw=17,bh=18,legs=7,hands=None,eyes='normal',cap=(0,0),h=0,feet=(0,0),knee=5,spread=5):
    """Front view with hands anywhere. hands: ((dx,dy),(dx,dy)) from the body's
    top corners. feet: how high each foot is lifted."""
    im=a.new(); d=ImageDraw.Draw(im)
    bottom=G-legs-1-h; top=bottom-bh; x=CX-bw//2
    for k,lift in zip((-1,1),feet):
        fy=G-h-lift
        a.line(d,[(CX+k*4,bottom),(CX+k*(knee+(2 if lift else 0)),(bottom+fy)//2),(CX+k*spread,fy-3)])
        a.shoe(d,CX+k*spread,fy,k)
    if hands is None: hands=((-4,bh),(4,bh))
    ends=[(x+hands[0][0],top+hands[0][1]),(x+bw+hands[1][0],top+hands[1][1])]
    for k,(hx,hy) in zip((-1,1),ends):
        sx=x+1 if k<0 else x+bw-1
        sy=top+bh-5
        arm(d,[(sx,sy),((sx+hx)//2+k*3,(sy+hy)//2+1),(hx,hy)])
    im.alpha_composite(bare(x,top,bw,bh,eyes)); put_cap(im,x,top,*cap); d=ImageDraw.Draw(im)
    for k,(hx,hy) in zip((-1,1),ends): glove(d,hx,hy,k)
    return im

# ---- 1. double jump flip ---------------------------------------------------

def tuck():
    """Curled up, facing the way he's going, centred on the picture."""
    im=a.new(); d=ImageDraw.Draw(im); x,top=34,27; hip=top+18
    # far knee and foot
    a.line(d,[(x+8,hip-1),(x+15,hip+2),(x+11,hip+6)]); c.shoe(im,x+11,hip+8,-10,SH)
    d=ImageDraw.Draw(im)
    a.line(d,[(x+3,hip-1),(x+9,hip+4),(x+4,hip+7)]); c.shoe(im,x+4,hip+10,-10)
    body=c.head(x,top,'normal'); im.alpha_composite(body); d=ImageDraw.Draw(im)
    a.line(d,[(x,top+12),(x+2,top+19),(x+9,top+19)]); a.glove(d,x+11,top+19,3)
    return im

TUCK=tuck()
# quarter turns only, so every pixel stays exactly as drawn (clockwise)
SPIN=[TUCK]+[TUCK.transpose(t) for t in (Image.ROTATE_270,Image.ROTATE_180,Image.ROTATE_90)]

def swoosh(n):
    """Two arcs trailing the spin."""
    def draw(d,cx,cy):
        for k in (0,180):
            s=90*n+k+150
            d.arc([cx-19,cy-19,cx+19,cy+19],s,s+55,fill=W,width=1)
    return draw

# ---- 2. doors ----------------------------------------------------------------

BUTT=[(-1,0),(0,1),(0,2),(0,3),(-1,4),(1,0),(1,4)]

def back(step=0,h=0,butt=BUTT):
    """Seen from behind: plain shell, cap on the other corner."""
    im=a.new(); d=ImageDraw.Draw(im); bh=18; bw=17
    bottom=G-8-h; top=bottom-bh; x=CX-8
    for k,lift in zip((-1,1),((3,0) if step==1 else (0,3) if step==2 else (0,0))):
        fy=G-h-lift
        a.line(d,[(CX+k*4,bottom),(CX+k*(5+(1 if lift else 0)),fy-3)])
        a.shoe(d,CX+k*5,fy,k)
    swing={0:(0,0),1:(-2,1),2:(1,-2)}[step]
    ends=[(x-4,bottom+swing[0]),(x+bw+4,bottom+swing[1])]
    for k,(hx,hy) in zip((-1,1),ends):
        sx=x+1 if k<0 else x+bw-1
        arm(d,[(sx,top+13),((sx+hx)//2+k*3,(top+13+hy)//2+1),(hx,hy)])
    d.rounded_rectangle([x,top,x+bw,top+bh],3,fill=a.SHELL,outline=O)
    d.line([(x+bw-1,top+3),(x+bw-1,top+bh-3)],fill=a.SHELL_SH)
    d.line([(x+3,top+bh-1),(x+bw-3,top+bh-1)],fill=a.SHELL_SH)
    # a tiny butt, ")(" low on the back
    bx=x+bw//2; by=top+bh-6
    for px,py in butt:
        d.point((bx+px,by+py),fill=(128,126,158,255))
    cap=cap_layer(x,top).transpose(Image.FLIP_LEFT_RIGHT)
    im.alpha_composite(shift(cap,2*x+bw-79,0)); d=ImageDraw.Draw(im)
    for k,(hx,hy) in zip((-1,1),ends): glove(d,hx,hy,k)
    return im

def stepping(step,eyes='normal'):
    """Front view, one foot up: walking toward us."""
    feet={0:(0,0),1:(3,0),2:(0,3)}[step]
    hands={0:((-4,18),(4,18)),1:((-5,16),(3,19)),2:((-3,19),(5,16))}[step]
    return front(hands=hands,eyes=eyes,feet=feet)

# ---- 4. celebration --------------------------------------------------------

def sparkle(x,y,s,col=GOLD):
    def draw(d,cx,cy):
        X,Y=cx+x,cy+y
        d.line([(X-s,Y),(X+s,Y)],fill=col); d.line([(X,Y-s),(X,Y+s)],fill=col)
        if s>2: d.rectangle([X-1,Y-1,X+1,Y+1],fill=W)
    return draw

def burst(r,s):
    pts=[(-1,-.25),(-.75,-.8),(0,-1.05),(.75,-.8),(1,-.25)]
    return tuple(sparkle(round(px*r),round(py*r)-27,s,GOLD if i%2==0 else W) for i,(px,py) in enumerate(pts))

# one fist punched up, the other by his side
PUMP=((-5,15),(6,-3))
def pump(h=0,legs=7,bh=18,eyes='happy',feet=(0,0),cap=(0,0)):
    return front(17,bh,legs,PUMP,eyes,cap,h,feet)

# ---- 5. drop in ----------------------------------------------------------------

def flail(n):
    hands=(((-7,-1),(8,5)),((-8,5),(7,-1)))[n]
    return front(16,19,8,hands,'normal',(0,-4-n),feet=((3,0),(0,3))[n],knee=7)

def lines_up(n):
    def draw(d,cx,cy):
        for i,(x,y) in enumerate(((-22,-10),(21,-4),(-18,-26))):
            yy=cy+y-((n*3+i*4)%7)
            d.line([(cx+x,yy-7),(cx+x,yy)],fill=W)
    return draw

def dust(dist,s):
    def draw(d,cx,cy):
        for k in (-1,1):
            a.puff(d,cx+k*(17+dist),cy-2,s)
            a.puff(d,cx+k*(24+dist),cy-4-dist//3,s-1)
            a.puff(d,cx+k*(20+dist),cy-9-dist//2,s-3)
    return draw

# ---- 6. die block ----------------------------------------------------------

def punch(h,legs=8,bh=19,eyes='normal',cap=(0,0)):
    """Jumping with one fist up, a little left of the cap."""
    return front(16,bh,legs,((-3,-9),(5,14)),eyes,cap,h,knee=6)

def star(x,y,s): return sparkle(x,y,s,W)

# ---- 8. cap tip ------------------------------------------------------------

def tip(stage,eyes='normal',bob=0):
    """0 reaching, 1 holding the cap, 2 cap lifted, 3 cap high with a bow."""
    im=a.new(); d=ImageDraw.Draw(im); bottom=G-8+bob; top=bottom-18; x=CX-8
    for k in (-1,1):
        a.line(d,[(CX+k*4,bottom),(CX+k*5,G-3)]); a.shoe(d,CX+k*5,G,k)
    cap=[(0,0),(-2,0),(-5,0),(-8,1)][stage]
    lh=[(x-6,top+12),(x-3,top+8),(x-5,top+7),(x-7,top+6)][stage]
    rh=(x+21,bottom)
    arm(d,[(x+1,top+13),((x+1+lh[0])//2-1,(top+13+lh[1])//2+2),lh]); arm(d,[(x+16,top+13),(x+22,top+15),(rh[0],rh[1]-2)])
    im.alpha_composite(bare(x,top,eyes=eyes)); put_cap(im,x,top,*cap); d=ImageDraw.Draw(im)
    glove(d,*lh,-1); glove(d,*rh,1)
    return im

# ---- the moves -------------------------------------------------------------

def moves():
    st=a.standing; air=lambda *q,**k:a.air(0,*q,**k)
    S=Step
    stand=S(st())
    crouch=S(air(19,16,5,'out'))
    squash=S(air(21,14,3,'out','blink',1))
    fall=air(16,19,8,'up','normal',-4)

    # 1
    flip=[(stand,8),(S(air(19,16,5,'back')),2),(S(air(15,20,9,'up'),0,6),2),(S(air(16,19,8,'up'),0,14),2),
          (S(air(17,18,4,'out'),0,20),2)]
    hs=[24,29,29,25]
    for n in range(4):
        flip.append((S(SPIN[n],0,hs[n],fx=(swoosh(n),)),2))
    flip+=[(S(air(17,18,4,'out','happy',-1),0,23),3),(S(air(17,18,6,'up','happy',-3),0,17),2),
           (S(fall,0,9),2),(S(fall,0,2),2),(squash,3),(S(st(eyes='happy')),8)]

    # 2 in
    walk=[c.stride(n/12,False) for n in range(12)]
    into=[(S(walk[(i*2)%12],-19+i*19//8,0),2) for i in range(9)]
    into+=[(stand,4),(S(back(0)),3),(S(back(1),0,1,tint=.1),3),(S(back(2),0,3,tint=.3),3),(S(back(1),0,5,tint=.55),3),
           (S(back(2),0,6,tint=.8),3),(S(None),10)]
    # 2 out
    out=[(S(None),8),(S(stepping(0),0,6,tint=.8),3),(S(stepping(1),0,5,tint=.55),3),(S(stepping(2),0,3,tint=.3),3),
         (S(stepping(1),0,1,tint=.1),3),(S(stepping(0)),3),(crouch,2),(S(st(eyes='happy',wave=1)),5),(S(st(eyes='happy',wave=2)),5),
         (S(st(eyes='happy',wave=1)),5),(stand,6)]

    # 3 pipe: the lip is PIPE pixels high, he stands on it
    pipe=[(S(st(),0,PIPE),10),(S(air(19,16,5,'out'),0,PIPE),2),(S(air(21,14,3,'out','blink',1),0,PIPE),3)]
    pin=lambda cap: front(15,21,7,((-1,-6),(1,-6)),'happy',(0,cap),spread=4,knee=4)
    pipe.append((S(pin(0),0,PIPE+4,clip=PIPE),2))
    for i,(h,cap) in enumerate(((PIPE-5,-1),(PIPE-12,-2),(PIPE-19,-3),(PIPE-26,-4),(PIPE-33,-6),(PIPE-39,-7))):
        pipe.append((S(pin(cap),0,h,clip=PIPE),2))
    pipe+=[(S(pin(-7),0,PIPE-46,clip=PIPE),2),(S(None),12)]

    # 4 celebrate
    pick=[(stand,8),(S(air(19,16,5,'out','happy')),2),(S(pump(0,9,20),0,6,fx=burst(22,1)),2),
          (S(pump(0,6,18,feet=(3,0),cap=(0,-2)),0,12,fx=burst(25,3)),3),
          (S(pump(0,6,18,feet=(3,0),cap=(0,-3)),0,13,fx=burst(28,2)),3),
          (S(pump(0,8,19,cap=(0,-4)),0,6,fx=burst(31,1)),2),
          (S(pump(0,3,15,'blink')),2),(S(pump()),10)]

    # 5 drop in
    drop=[(S(None),8)]
    for i,h in enumerate((62,52,41,29,16,5)):
        drop.append((S(flail(i%2),0,h,fx=(lines_up(i),)),2))
    drop+=[(S(front(23,14,2,((-6,9),(6,9)),'blink',(0,-7),spread=8,knee=9),fx=(dust(5,4),)),3),
           (S(front(21,14,3,((-7,7),(7,7)),'blink',(0,-9),spread=7,knee=8),fx=(dust(8,4),)),3),
           (S(front(19,16,5,((-7,8),(7,8)),'blink',(0,-7),knee=7),fx=(dust(10,3),)),2),
           (S(front(16,19,8,((-6,10),(6,10)),'normal',(0,-3))),3),
           (S(air(19,16,5,'out','happy',0)),3),(S(st(eyes='happy')),12)]

    # 6 die block
    die=[(stand,8),(S(air(19,16,5,'out')),3),(S(punch(0),0,4),2),(S(punch(0),0,9),2),
         (S(punch(0,6,17,'blink'),0,HIT,fx=(star(-18,-38,3),star(12,-36,2)),prop=3),2),
         (S(punch(0,6,18,'blink'),0,HIT-2,fx=(star(-21,-40,2),star(15,-39,1)),prop=4),2),
         (S(air(17,18,6,'out','happy',-2),0,9,prop=2),2),(S(fall,0,4,prop=0),2),(squash,3),(S(st(eyes='happy')),12)]

    # 7 drop through a ledge
    ledge=[(S(st(),0,LEDGE),10),(S(air(19,16,5,'out'),0,LEDGE),2),(S(air(21,14,3,'out','blink',1),0,LEDGE),3),
           (S(front(16,19,7,((-5,-1),(5,-1)),'normal',(0,-3),feet=(2,2)),0,LEDGE-4),2),
           (S(front(15,20,9,((-4,-5),(4,-5)),'normal',(0,-5)),0,LEDGE-11),2),
           (S(front(15,20,9,((-4,-5),(4,-5)),'normal',(0,-6)),0,LEDGE-20),2),
           (S(fall,0,3),2),(squash,3),(S(air(19,16,5,'out','blink')),2),(stand,10)]

    # 8 idle trick
    idle=[(stand,12),(S(tip(0)),3),(S(tip(1)),4),(S(tip(2,'happy')),3),(S(tip(3,'happy',1)),12),
          (S(tip(2,'happy')),3),(S(tip(1,'happy')),4),(S(tip(0)),2),(stand,10)]

    return [('Double jump',flip,None),('Into a door',into,'door'),('Out of a door',out,'door'),
            ('Down a pipe',pipe,'pipe'),('Pick a game',pick,None),('Drop in',drop,None),
            ('Die block',die,'die'),('Drop through',ledge,'ledge'),('Cap tip',idle,None)]

PIPE=22      # height of the pipe's mouth above the floor
LEDGE=26     # height of the ledge's top
BLOCK=49     # height of the die block's underside, at rest
HIT=15       # how high his feet are when the fist meets the block
