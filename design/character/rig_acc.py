from PIL import Image, ImageDraw
from math import sin, cos, pi
O=(30,22,32,255); W=(242,242,242,255); SH=(190,190,204,255); SCR=(42,42,54,255)
PINK=(255,128,160,255); RED=(216,62,72,255)
# body w/h, leg length, shoe scale, glove radius
SIZES={'S':(17,19,7,0.6,3),'M':(20,23,10,0.8,3),'L':(24,28,13,1.0,4)}
G=72; CX=40

def line(d,p): d.line(p,fill=O,width=3,joint='curve')

def shoe(d,x,y,f,s,fill=W):
    X=lambda a:x+f*round(a*s); Y=lambda a:y+round(a*s)
    def E(a,b,c,e,col): d.ellipse([min(X(a),X(c)),Y(b),max(X(a),X(c)),Y(e)],fill=col)
    def R(a,b,c,e,col): d.rectangle([min(X(a),X(c)),Y(b),max(X(a),X(c)),Y(e)],fill=col)
    E(-5,-5,3,1,O); R(-2,-5,8,1,O); E(3,-8,15,1,O)
    d.ellipse([min(X(-5),X(3))+1,Y(-5)+1,max(X(-5),X(3))-1,y],fill=fill)
    R(-2,-4,8,0,fill) if s>0.7 else d.rectangle([min(X(-2),X(8)),Y(-5)+1,max(X(-2),X(8)),y],fill=fill)
    d.ellipse([min(X(3),X(15))+1,Y(-8)+1,max(X(3),X(15))-1,y],fill=fill)
    R(0,-4,4,-3,RED)
    # sole line: the bottom row of white becomes a light grey-purple
    img=d._image
    if fill==W:
        for px in range(min(X(-5),X(15))-1,max(X(-5),X(15))+2):
            if 0<=px<img.width and 0<=y<img.height and img.getpixel((px,y))==W: img.putpixel((px,y),SH)

def glove(d,x,y,r,side=1,wave=False):
    if wave:
        for dx,dy in [(-r,-r),(-1,-r-2),(r-2,-r-1)]:
            d.rounded_rectangle([x+dx,y+dy,x+dx+3,y+dy+r+2],1,fill=W,outline=O)
    d.ellipse([x-r,y-r,x+r,y+r],fill=W,outline=O)
    d.ellipse([x-side*r-1,y-2,x-side*r+2,y+1],fill=W,outline=O)
    d.line([(x-side*(r-2),y-1),(x-side*(r-2),y+2)],fill=SH)

ACC=None
def shell_part(x0,top,bw,bh,shell,size,side,buttons):
    im=Image.new('RGBA',(80,80),(0,0,0,0)); d=ImageDraw.Draw(im)
    x,y,x1,y1=x0,top,x0+bw,top+bh
    d.rounded_rectangle([x,y,x1,y1],3,fill=shell,outline=O)
    if side:
        dk=tuple(int(c*0.72) for c in shell[:3])+(255,)
        d.rectangle([x+1,y+2,x+3,y1-2],fill=dk); d.line([(x+4,y+1),(x+4,y1-1)],fill=O)
    sx0=x+(6 if side else 3); sx1=x1-(2 if side else 3); sy0=y+3
    sh={'S':9,'M':11,'L':13}[size]; sy1=sy0+sh
    d.rounded_rectangle([sx0,sy0,sx1,sy1],2,fill=SCR)
    mid=(sx0+sx1)//2
    ew,eh,gap={'S':(2,3,2),'M':(3,4,2),'L':(3,5,3)}[size]
    ey=sy0+2+(sy1-sy0-9)//2
    for ex in (mid-gap-ew+1, mid+gap):
        d.rectangle([ex,ey,ex+ew,ey+eh],fill=W)
        d.line([(ex+ew,ey+1),(ex+ew,ey+2)],fill=O)
    py=sy0+6+(sy1-sy0-9)//2
    d.rectangle([sx0+1,py,sx0+2,py+1],fill=PINK); d.rectangle([sx1-2,py,sx1-1,py+1],fill=PINK)
    bx,by=(sx0+sx1)//2,(sy1+y1)//2+1
    ACC(d,x,sy1,x1,y1)
    if buttons:
        cy=(sy1+y1)//2+1; a=2 if size=='S' else 3
        left=x+(5 if side else 2)+a+1; right=x1-a-3
        d.rectangle([left-a,cy-(1 if a>2 else 0),left+a,cy+(1 if a>2 else 0)],fill=O)
        d.rectangle([left-(1 if a>2 else 0),cy-a,left+(1 if a>2 else 0),cy+a],fill=O)
        for dx,dy in [(0,-a),(0,a),(-a,0),(a,0)]:
            d.rectangle([right+dx,cy+dy,right+dx+(1 if a>2 else 0),cy+dy+(1 if a>2 else 0)],fill=O)
    return im

def front(size='L',shell=W,buttons=True):
    bw,bh,leg,s,r=SIZES[size]
    im=Image.new('RGBA',(80,80),(0,0,0,0)); d=ImageDraw.Draw(im)
    bottom=G-leg-int(3*s); top=bottom-bh; x=CX-bw//2
    for k in (-1,1):
        line(d,[(CX+k*bw//5,bottom),(CX+k*(bw//5+1),G-3)])
        shoe(d,CX+k*int(7*s+1),G,k,s)
    line(d,[(x+1,top+bh//2),(x-int(7*s),top+bh//2+int(6*s)),(x-int(3*s),bottom-1)])
    line(d,[(x+bw-1,top+bh//2),(x+bw+int(7*s),top+bh//2-2),(x+bw+int(8*s),top+bh//2-int(10*s))])
    im.alpha_composite(shell_part(x,top,bw,bh,shell,size,False,buttons)); d=ImageDraw.Draw(im)
    glove(d,x-int(5*s),bottom+1,r,-1); glove(d,x+bw+int(8*s),top+bh//2-int(10*s)-2,r,1,True)
    return im

def run(t,size='L',shell=W,buttons=True):
    bw,bh,leg,s,r=SIZES[size]
    im=Image.new('RGBA',(80,80),(0,0,0,0)); d=ImageDraw.Draw(im)
    bob=round(abs(sin(2*pi*t))*2)
    hip=G-leg-int(3*s)-bob; top=hip-bh; x=CX-bw//2
    stride=leg*0.85
    def legdraw(ph,fill,hx):
        fx=CX+round(stride*cos(2*pi*ph))-2; lift=max(0,-sin(2*pi*ph))*leg*0.7
        ax,ay=fx,round(G-3*s-lift)
        line(d,[(hx,hip-1),((hx+ax)//2+3,(hip+ay)//2),(ax,ay)])
        shoe(d,ax,ay+round(3*s),1,s,fill)
    def armdraw(ph,sx):
        a=cos(2*pi*ph); sy=top+bh*6//10
        hx=sx+round(a*11*s); hy=sy+round((1-abs(a))*5*s)+round(2*s)
        line(d,[(sx,sy),((sx+hx)//2-2,(sy+hy)//2+round(4*s)),(hx,hy)])
        glove(d,hx,hy,r)
    armdraw(t,x+bw-2)            # far arm, behind the body
    legdraw(t+0.5,SH,CX+3)       # far leg
    legdraw(t,W,CX-2)            # near leg
    body=shell_part(x,top,bw,bh,shell,size,True,buttons)
    body=body.transform(body.size,Image.AFFINE,(1,0.13,-0.13*hip,0,1,0),Image.NEAREST)  # lean forward
    im.alpha_composite(body); d=ImageDraw.Draw(im)
    armdraw(t+0.5,x+4)           # near arm, in front
    return im
