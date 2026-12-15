from PIL import Image, ImageDraw
from math import sin, cos, pi
from rig import O,W,SH,SCR,PINK,RED,G,CX,line,shoe,glove
S,R=0.6,3
BW,BH,LEG=20,26,7

def shell(x,top,mood,layout):
    im=Image.new('RGBA',(80,80),(0,0,0,0)); d=ImageDraw.Draw(im)
    x1,y1=x+BW,top+BH
    d.rounded_rectangle([x,top,x1,y1],2,fill=W,outline=O)      # squarer corners
    sx0,sy0,sx1,sy1=x+2,top+2,x1-2,top+12
    d.rounded_rectangle([sx0,sy0,sx1,sy1],1,fill=SCR)
    mid=(sx0+sx1)//2
    for k,ex in enumerate((mid-4,mid+2)):
        ey=sy0+2
        if mood=='speed':      # >>
            for dx,dy in ((0,0),(1,1),(2,2),(1,3),(0,4)): d.rectangle([ex+dx,ey+dy,ex+dx+1,ey+dy],fill=W)
        else:
            d.rectangle([ex,ey,ex+2,ey+3],fill=W); d.point((ex+2,ey+1),fill=O); d.point((ex+2,ey+2),fill=O)
    for bx in (sx0+1,sx1-3):   # bigger cheeks
        d.rectangle([bx,sy1-3,bx+2,sy1-2],fill=PINK)
    def bow(cx,cy):
        for f in (-1,1): d.polygon([(cx,cy-1),(cx+f*5,cy-3),(cx+f*5,cy+3),(cx,cy+1)],fill=RED)
        d.rectangle([cx-1,cy-1,cx,cy+1],fill=(150,36,52,255))
    def pad(cx,cy):
        d.rectangle([cx-3,cy-1,cx+3,cy+1],fill=O); d.rectangle([cx-1,cy-3,cx+1,cy+3],fill=O)
    def dot(cx,cy): d.rectangle([cx-1,cy-1,cx+1,cy+1],fill=O)
    mx=x+BW//2
    if layout=='A':
        bow(mx,top+16); pad(x+5,y1-5); dot(x1-4,y1-7); dot(x1-7,y1-3)
    elif layout=='B':
        pad(x+5,top+17); dot(x1-4,top+15); dot(x1-7,top+19); bow(mx,y1-2)
    else:
        bow(mx,top+17)
    return im

def front(layout='A',mood='normal'):
    im=Image.new('RGBA',(80,80),(0,0,0,0)); d=ImageDraw.Draw(im)
    bottom=G-LEG-int(3*S); top=bottom-BH; x=CX-BW//2
    for k in (-1,1):
        line(d,[(CX+k*4,bottom),(CX+k*5,G-3)]); shoe(d,CX+k*5,G,k,S)
    line(d,[(x+1,top+14),(x-5,top+19),(x-4,bottom-1)])
    line(d,[(x+BW-1,top+13),(x+BW+4,top+11),(x+BW+5,top+6)])
    im.alpha_composite(shell(x,top,mood,layout)); d=ImageDraw.Draw(im)
    glove(d,x-4,bottom,R,-1); glove(d,x+BW+5,top+4,R,1,True)
    return im

def run(t,layout='A'):
    im=Image.new('RGBA',(80,80),(0,0,0,0)); d=ImageDraw.Draw(im)
    bob=round(abs(sin(2*pi*t))*2); hip=G-LEG-int(3*S)-bob; top=hip-BH; x=CX-BW//2
    def leg(ph,fill,hx):
        fx=CX+round(LEG*.95*cos(2*pi*ph))-1; lift=max(0,-sin(2*pi*ph))*LEG*.7
        ax,ay=fx,round(G-3*S-lift)
        line(d,[(hx,hip-1),((hx+ax)//2+2,(hip+ay)//2),(ax,ay)]); shoe(d,ax,ay+2,1,S,fill)
    def arm(ph,sx):
        a=cos(2*pi*ph); sy=top+16; hx=sx+round(a*8); hy=sy+round((1-abs(a))*3)+1
        line(d,[(sx,sy),((sx+hx)//2-1,(sy+hy)//2+3),(hx,hy)]); glove(d,hx,hy,R)
    arm(t,x+BW-2); leg(t+.5,SH,CX+3); leg(t,W,CX-3)
    b=shell(x+2,top,'speed',layout)        # flat: the body just sits a bit ahead
    im.alpha_composite(b); d=ImageDraw.Draw(im)
    arm(t+.5,x+2)
    return im
