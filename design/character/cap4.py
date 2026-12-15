from PIL import Image, ImageDraw
exec(open('size.py').read().split("c=Image.new")[0])
def cap(im,cx,cy,brim):
    # u runs along the cap's base (up and right at 45 degrees), v out from the corner
    k=0.7071; R=5.6; px={}
    for y in range(im.height):
        for x in range(im.width):
            dx,dy=x-cx,y-cy
            u=(dx-dy)*k*brim; v=(-dx-dy)*k
            DK=(150,36,52,255)
            if v>=-0.4 and (u/5.6)**2+(v/4.7)**2<=1: px[x,y]=DK if v<1.2 else r.RED
            elif u>=3 and ((u-6)/5.6)**2+((v-0.7)/1.7)**2<=1: px[x,y]=DK
            elif u*u+(v-5.1)**2<=1.1: px[x,y]=DK
    for p in [p for p in px if sum((p[0]+a,p[1]+b) in px for a,b in ((1,0),(-1,0),(0,1),(0,-1)))<=1]: del px[p]
    for (x,y) in px:
        for n in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
            if n not in px and 0<=n[0]<im.width and 0<=n[1]<im.height: im.putpixel(n,r.O)
    for p,col in px.items(): im.putpixel(p,col)
c=Image.new('RGBA',(52*2,52),(122,84,104,255))
for i,brim in enumerate((1,-1)):
    one=make(10,18)
    # top-left corner of the body inside the cropped picture
    cap(one,32-14+1,(72-7-1-18)-34+1,brim)
    c.alpha_composite(one,(i*52,6))
c.resize((c.width*10,c.height*10),Image.NEAREST).convert('RGB').save('cap.png')
