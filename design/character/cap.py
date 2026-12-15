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
            if v>=-0.4 and (u/5.8)**2+(v/6.6)**2<=1: px[x,y]=DK if v<1.2 else r.RED
            elif -0.6<=v<=2.2 and 4<=u<=9.6 and not (u>8.6 and v>1.2): px[x,y]=DK
            elif u*u+(v-7)**2<=1.2: px[x,y]=DK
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
