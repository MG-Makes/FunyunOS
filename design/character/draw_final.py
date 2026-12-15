from PIL import Image, ImageDraw
import rig_bow as r
def line(d,pts):
    # the same 2 x 2 brush everywhere, so every limb is equally thick
    for (x0,y0),(x1,y1) in zip(pts,pts[1:]):
        n=max(abs(x1-x0),abs(y1-y0),1)
        for i in range(n+1):
            x=round(x0+(x1-x0)*i/n); y=round(y0+(y1-y0)*i/n)
            d.rectangle([x,y,x+1,y+1],fill=r.O)
r.line=line
s=open('rig_bow.py').read()
s=s.replace("    for f in (-1,1): d.polygon([(bx,by),(bx+f*4,by-2),(bx+f*4,by+2)],fill=O)\n",
"""    # two separate triangles where the buttons would be, pointing at each other
    for edge,f in ((x+3,1),(x1-3,-1)):
        for i,h in enumerate((2,1,1,0)): d.line([(edge+f*i,by-h),(edge+f*i,by+h)],fill=O)
""")
open('rig_bow.py','w').write(s)
import importlib; importlib.reload(r); r.line=line
c=Image.new('RGBA',(52,44),(122,84,104,255))
c.alpha_composite(r.front('S',buttons=False).crop((14,34,66,78)),(0,0))
c.resize((520,440),Image.NEAREST).convert('RGB').save('small_bow.png')
