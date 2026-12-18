from PIL import Image, ImageDraw
from math import sin, cos, pi, radians, sqrt
import anim as a
O,W,SH,SCR,RED,G,CX=a.O,a.W,a.SH,a.SCR,a.RED,a.G,a.CX
FAR=(84,66,96,255); SIDE=(172,172,190,255); PINK=a.r.PINK

def blob(im,inside,box,colour):
    """Fill the pixels a shape covers, then outline them: clean at any angle."""
    px={}
    for y in range(box[1],box[3]+1):
        for x in range(box[0],box[2]+1):
            hits=[c for i in range(3) for j in range(3) for c in [inside(x+(i-1)/3,y+(j-1)/3)] if c]
            if len(hits)>=5: px[x,y]=max(set(hits),key=hits.count)
    for (x,y) in px:
        for n in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
            if n not in px and 0<=n[0]<80 and 0<=n[1]<80: im.putpixel(n,O)
    for p,c in px.items():
        if 0<=p[0]<80 and 0<=p[1]<80: im.putpixel(p,colour.get(c,c) if isinstance(colour,dict) else c)

def ell(u,v,cx,cy,rx,ry): return ((u-cx)/rx)**2+((v-cy)/ry)**2<=1

# hands: a round mitten with a tiny thumb
def glove(d,x,y,side=1,wave=False,fill=W):
    x,y=int(round(x)),int(round(y))
    px=set((x+i,y+j) for j,w in zip(range(-3,4),(1,2,3,3,3,2,1)) for i in range(-w,w+1))
    px|={(x-side*3+i,y-3+j) for i in (0,-side) for j in (0,1)}      # the tiny thumb
    im=d._image
    for (px_,py_) in px:
        for nx,ny in ((px_+1,py_),(px_-1,py_),(px_,py_+1),(px_,py_-1)):
            if (nx,ny) not in px and 0<=nx<80 and 0<=ny<80: im.putpixel((nx,ny),O)
    for p in px:
        if 0<=p[0]<80 and 0<=p[1]<80: im.putpixel(p,fill)
    d.point((x-side*2,y-2),fill=SH); d.point((x-side*2,y-1),fill=SH)  # crease under the thumb
a.glove=glove

# side-on clown shoe, ankle at (x,y), angle in degrees (+ is toe up)
def shoe(im,x,y,ang,fill=W):
    c,s=cos(radians(ang)),sin(radians(ang))
    def inside(px,py):
        dx,dy=px-x,py-y
        u=dx*c-dy*s; v=dx*s+dy*c
        sole=v<=2.2
        if not sole: return None
        if ell(u,v,-0.6,0.2,2.8,2.6) or (0<=u<=5 and -1.4<=v<=2.2) or ell(u,v,5.6,-0.4,3.8,3.0):
            if -0.5<=u<=3.0 and -2.6<=v<=-0.9: return RED
            if 1.2<v: return SH
            return fill
    blob(im,inside,(int(x)-12,int(y)-12,int(x)+12,int(y)+12),{})

def limb(d,p0,p1,length,bend,col=O):
    """Two equal segments with a knee or elbow; bend +1 points forward."""
    dx,dy=p1[0]-p0[0],p1[1]-p0[1]; dist=max(sqrt(dx*dx+dy*dy),.1)
    h=sqrt(max(length**2-(dist/2)**2,0))
    nx,ny=dy/dist,-dx/dist
    if nx*bend<0: nx,ny=-nx,-ny
    mid=(round((p0[0]+p1[0])/2+nx*h),round((p0[1]+p1[1])/2+ny*h))
    for (x0,y0),(x1,y1) in ((p0,mid),(mid,p1)):
        n=max(abs(x1-x0),abs(y1-y0),1)
        for i in range(int(n)+1):
            qx=round(x0+(x1-x0)*i/n); qy=round(y0+(y1-y0)*i/n); d.rectangle([qx,qy,qx+1,qy+1],fill=col)

# the body turned a little: a shaded side behind the front face
def head34(x,top,bh=18,eyes='normal',capdy=0):
    im=a.new(); d=ImageDraw.Draw(im)
    d.rounded_rectangle([x-4,top,x+9,top+bh],3,fill=SIDE,outline=O)
    d.rounded_rectangle([x,top,x+15,top+bh],3,fill=W,outline=O)
    sx0,sx1,sy0,sy1=x+2,x+13,top+3,top+13
    d.rounded_rectangle([sx0,sy0,sx1,sy1],2,fill=SCR)
    ex=(x+5,x+10); ey=sy0+2
    for e in ex:
        if eyes=='speed':
            for dx,dy in ((0,0),(1,1),(0,2)): d.rectangle([e+dx-1,ey+dy,e+dx,ey+dy],fill=W)
        else:
            d.rectangle([e-1,ey,e+1,ey+3],fill=W); d.line([(e+1,ey+1),(e+1,ey+2)],fill=O)
    for bx in (sx0+1,sx1-2): d.rectangle([bx,sy0+6,bx+1,sy0+7],fill=PINK)
    cx=x-4
    c=a.new(); a.ns['cap'](c,cx+3.5,top+3.5,1)
    def p(px,py,col): c.putpixel((cx+px-18,top+py-18),col)
    for px in (20,21,22): p(px,17,RED); p(px,16,O)
    p(19,17,O)
    for px,py in ((21,17),(22,17),(22,18)): p(px,py,a.BADGE)
    im.alpha_composite(c,(0,capdy))
    return im

def lean(im,top,bh,amount):
    """Lean forward by sliding rows over in whole pixels, so nothing smears."""
    out=a.new()
    for y in range(80):
        k=max(0,min(1,(top+bh-y)/bh)); out.paste(im.crop((0,y,80,y+1)),(round(k*amount),y))
    return out

def track(p,keys):
    p%=1.0; keys=keys+[(keys[0][0]+1,)+keys[0][1:]]
    for k0,k1 in zip(keys,keys[1:]):
        if k0[0]<=p<=k1[0]:
            t=(p-k0[0])/(k1[0]-k0[0]); return [u+(v-u)*t for u,v in zip(k0[1:],k1[1:])]

#  phase, foot x, lift, foot angle
WALK=[(0,7,0,28),(.12,4,0,0),(.38,-4,0,0),(.50,-7,0,-32),(.64,-5,3,-45),(.78,1,4,-10),(.90,6,2,22)]
RUN =[(0,10,0,24),(.16,1,0,0),(.32,-8,0,-32),(.46,-15,6,-75),(.60,-10,12,-60),(.73,1,10,-12),(.87,13,5,30)]
# phase within a step, body height
WALK_BOB=[(0,0),(.25,-1),(.5,1),(.75,1)]
RUN_BOB =[(0,0),(.22,-2),(.6,1),(.84,4)]

def stride(p,run):
    keys,bobs=(RUN,RUN_BOB) if run else (WALK,WALK_BOB)
    bob=round(track((p%.5)*2,bobs)[0]); leg=13 if run else 11
    hip=G-leg-bob; bh=18
    if run: bh=17 if bob<-1 else 19 if bob>2 else 18
    top=hip-bh; x=CX-6
    im=a.new(); d=ImageDraw.Draw(im)
    def legs(ph,hx,col,fill):
        fx,lift,ang=track(ph,keys); ankle=(round(hx+fx),round(G-3-lift))
        limb(d,(hx,hip-1),ankle,7.6 if run else 6.4,1,col); shoe(im,ankle[0],ankle[1],ang,fill)
    def arm(ph,sx,col,fill):
        s=cos(2*pi*ph); sy=top+14
        if run:    # bent elbows, pumping from high behind to chest height in front
            hand=(round(sx+s*12),round(sy+4-max(0,s)*4-max(0,-s)*7))
            limb(d,(sx,sy),hand,7,-1,col)
        else:
            hand=(round(sx+s*6),round(sy+5-abs(s)*2)); limb(d,(sx,sy),hand,4,-1,col)
        glove(d,hand[0],hand[1],1,fill=fill)
    arm(p,x+13,FAR,SH)                       # far arm swings with the near leg
    legs(p+.5,x+9,FAR,SH)                    # far leg
    legs(p,x+3,O,W)                          # near leg
    body=head34(x,top,bh,capdy=(-1 if run and bob>2 else 0))
    if run: body=lean(body,top,bh,2)
    im.alpha_composite(body); d=ImageDraw.Draw(im)
    arm(p+.5,x,O,W)                          # near arm in front
    if run and (p%.5)<.17:                   # dust as a foot lands
        k=(p%.5)/.17
        a.puff(d,round(CX-9-k*8),G-2,round(3-k*2)); a.puff(d,round(CX-14-k*9),G-4,round(2-k*2))
    return im

def fast(n):
    im=a.new(); d=ImageDraw.Draw(im); top=G-9-18-(n%2); x=CX-4
    for k,y in enumerate((top+5,top+13,top+21)):
        off=(n*5+k*7)%12; d.line([(x-22-off,y),(x-13-off,y)],fill=W)
    limb(d,(x+12,top+13),(x-9,top+10),10.6,-1,FAR); glove(d,x-10,top+9,1,fill=SH)
    cx,cy=CX+1,G-5
    d.ellipse([cx-13,cy-6,cx+13,cy+5],fill=(255,255,255,70))
    for k in range(4):                       # smeared shoes spinning
        t=2*pi*(n/16+k/4); px=cx+round(9*cos(t)); py=cy+round(4*sin(t))
        d.arc([cx-12,cy-5,cx+12,cy+4],int(t*180/pi)-55,int(t*180/pi),fill=SH,width=2)
        shoe(im,px-2,py,-t*180/pi+90 if sin(t)<0 else 0,W if k%2==0 else SH)
    body=lean(head34(x,top,18,'speed'),top,18,4)
    im.alpha_composite(body); d=ImageDraw.Draw(im)
    limb(d,(x,top+13),(x-13,top+17),7,-1); glove(d,x-14,top+17,1)
    return im

WALKF=[(stride(n/12,False),2) for n in range(12)]
RUNF=[(stride(n/12,True),1) for n in range(12)]
FASTF=[(fast(n),2) for n in range(4)]
# the other moves are redrawn so they pick up the mitten hands
def rebuild():
    st=a.standing; air=a.air
    idle=[(st(),20),(st(bob=1),10),(st(),10),(st(eyes='blink'),3),(st(),9),(st(wave=1),5),(st(eyes='happy',wave=2),5),(st(eyes='happy',wave=1),5),(st(eyes='happy',wave=2),5),(st(),8)]
    stop=[(a.stop(0),3),(a.stop(1),4),(a.stop(2),3),(a.stop(3),20)]
    jump=[(st(),8),(air(0,19,15,4,'back'),3),(air(5,15,20,9,'up'),3),(air(12,16,19,8,'up'),3),(air(17,17,18,4,'out','happy',-1),7),(air(14,17,18,6,'up','normal',-3),3),(air(8,16,19,8,'up','normal',-4),3),(air(2,16,19,8,'up','normal',-4),2),(st(),8)]
    land=[(air(8,16,19,8,'up','normal',-4),4),(air(0,21,14,3,'out','blink',1,3),3),(air(0,19,16,5,'out','blink',0,2),3),(air(0,16,19,8,'back','happy',-2,1),3),(st(eyes='happy'),4),(st(),7)]
    return [('Idle',idle),('Walk',WALKF),('Run',RUNF),('Fast run',FASTF),('Stop',stop),('Jump',jump),('Land',land)]
