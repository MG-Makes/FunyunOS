from anim3 import *
from PIL import ImageFont
ANIMS=rebuild(); SPEED={'Walk':1,'Run':3,'Fast run':5}
seqs={n:[im for im,t in f for _ in range(t)] for n,f in ANIMS}
TOP=22; FLOOR=G-TOP
def panel(name,tick,scale):
    s=seqs[name]; c=Image.new('RGBA',(80,56),(122,84,104,255)); d=ImageDraw.Draw(c)
    d.rectangle([0,FLOOR,79,55],fill=(176,112,62,255))
    for gx in range(0,80,16):
        px=(gx-tick*SPEED.get(name,0))%80; d.line([(px,FLOOR+2),(px,55)],fill=(120,70,36,255))
    d.line([(0,FLOOR),(79,FLOOR)],fill=O)
    c.alpha_composite(s[tick%len(s)].crop((0,TOP,80,TOP+56)),(0,0))
    big=c.resize((80*scale,56*scale),Image.NEAREST); ImageDraw.Draw(big).text((10,8),name,fill=W,font=ImageFont.load_default(size=26))
    return big
def gif(names,cols,scale,path,speed=40):
    rows=(len(names)+cols-1)//cols; w,h=80*scale,56*scale; out=[]
    for t in range(240):
        g=Image.new('RGBA',(cols*w+(cols-1)*6,rows*h+(rows-1)*6),O)
        for i,n in enumerate(names): g.paste(panel(n,t,scale),((i%cols)*(w+6),(i//cols)*(h+6)))
        out.append(g.convert('RGB'))
    out[0].save(path,save_all=True,append_images=out[1:],duration=speed,loop=0)
gif(['Walk','Run','Fast run','Stop'],2,7,'moves3_close.gif')
gif([n for n,_ in ANIMS],4,4,'moves3.gif')
sheet=Image.new('RGBA',(6*64,4*56),(122,84,104,255)); d=ImageDraw.Draw(sheet)
for j,f in enumerate((WALKF[::2],RUNF[::2],FASTF,STOPF)):
    d.line([(0,j*56+50),(383,j*56+50)],fill=O)
    for i,(im,_) in enumerate(f): sheet.alpha_composite(im.crop((8,22,72,78)),(i*64,j*56))
sheet.resize((sheet.width*4,sheet.height*4),Image.NEAREST).convert('RGB').save('sheet3.png')
