from anim import *
from PIL import ImageFont
seqs=[[im for im,t in a for _ in range(t)] for _,a in ANIMS]
print([len(s) for s in seqs])
def panel(im,label,tick,move):
    c=Image.new('RGBA',(80,60),(122,84,104,255)); d=ImageDraw.Draw(c)
    d.rectangle([0,52,79,59],fill=(176,112,62,255)); d.line([(0,52),(79,52)],fill=O)
    for gx in range(0,80,20):
        px=(gx-(tick*move))%80; d.line([(px,54),(px,58)],fill=(140,82,40,255))
    c.alpha_composite(im.crop((0,20,80,80)),(0,0))
    # redraw nothing below the floor line except shoe outlines
    big=c.resize((400,300),Image.NEAREST); ImageDraw.Draw(big).text((10,8),label,fill=W,font=ImageFont.load_default(size=22))
    return big
MOVE={'Run':2,'Fast run':5}
frames=[]
for t in range(0,240):
    g=Image.new('RGBA',(1206,606),O)
    for i,((name,_),s) in enumerate(zip(ANIMS,seqs)):
        g.paste(panel(s[t%len(s)],name,t,MOVE.get(name,0)),((i%3)*403,(i//3)*306))
    frames.append(g.convert('RGB'))
frames[0].save('moves.gif',save_all=True,append_images=frames[1:],duration=40,loop=0)
# contact sheet of every drawn frame
cols=max(len(a) for _,a in ANIMS)
sheet=Image.new('RGBA',(cols*60,6*56),(122,84,104,255))
for j,(_,a) in enumerate(ANIMS):
    for i,(im,_) in enumerate(a): sheet.alpha_composite(im.crop((10,20,70,76)),(i*60,j*56))
sheet.resize((sheet.width*3,sheet.height*3),Image.NEAREST).convert('RGB').save('moves_sheet.png')
