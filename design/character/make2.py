from anim2 import *
from PIL import ImageFont
ANIMS=rebuild()
SPEED={'Walk':1,'Run':3,'Fast run':5}
seqs={n:[im for im,t in f for _ in range(t)] for n,f in ANIMS}
def panel(name,tick,scale,size):
    s=seqs[name]; c=Image.new('RGBA',(80,56),(122,84,104,255)); d=ImageDraw.Draw(c)
    d.rectangle([0,52,79,55],fill=(176,112,62,255))
    for gx in range(0,80,16):
        px=(gx-tick*SPEED.get(name,0))%80; d.line([(px,53),(px,55)],fill=(120,70,36,255))
    d.line([(0,52),(79,52)],fill=O)
    c.alpha_composite(s[tick%len(s)].crop((0,22,80,78)),(0,0))
    big=c.resize((80*scale,56*scale),Image.NEAREST); ImageDraw.Draw(big).text((10,8),name,fill=W,font=ImageFont.load_default(size=size))
    return big
def gif(names,cols,scale,path):
    rows=(len(names)+cols-1)//cols; w,h=80*scale,56*scale; out=[]
    for t in range(240):
        g=Image.new('RGBA',(cols*w+(cols-1)*6,rows*h+(rows-1)*6),O)
        for i,n in enumerate(names): g.paste(panel(n,t,scale,26),((i%cols)*(w+6),(i//cols)*(h+6)))
        out.append(g.convert('RGB'))
    out[0].save(path,save_all=True,append_images=out[1:],duration=40,loop=0)
gif(['Walk','Run'],2,8,'walk_run.gif')
gif([n for n,_ in ANIMS],4,4,'moves2.gif')
sheet=Image.new('RGBA',(12*64,3*56),(122,84,104,255))
for j,f in enumerate((WALKF,RUNF,FASTF)):
    for i,(im,_) in enumerate(f): sheet.alpha_composite(im.crop((8,22,72,78)),(i*64,j*56))
sheet.resize((sheet.width*2,sheet.height*2),Image.NEAREST).convert('RGB').save('sheet2.png')
up=Image.new('RGBA',(6*64,2*56),(122,84,104,255))
for j,f in enumerate((WALKF,RUNF)):
    for i in range(6): up.alpha_composite(f[i*2][0].crop((8,22,72,78)),(i*64,j*56))
up.resize((up.width*4,up.height*4),Image.NEAREST).convert('RGB').save('sheet_big.png')
