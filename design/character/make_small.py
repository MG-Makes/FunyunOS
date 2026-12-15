from PIL import Image, ImageDraw
from small import *
WALL=(122,84,104,255)
def up(im,k): return im.resize((im.width*k,im.height*k),Image.NEAREST)
sh=Image.new('RGBA',(150,56),WALL)
for i,l in enumerate('ABC'): sh.alpha_composite(front(l).crop((16,22,66,78)),(i*50,0))
up(sh,8).convert('RGB').save('small_front.png')
frames=[]
for n in range(10):
    c=Image.new('RGBA',(160,56),(0,0,0,255)); d=ImageDraw.Draw(c)
    for i,(bg,floor,ln) in enumerate([((122,84,104),(176,112,62),(140,82,40)),((44,34,56),(70,54,66),(96,76,88))]):
        d.rectangle([i*80,0,i*80+79,55],fill=bg); d.rectangle([i*80,48,i*80+79,55],fill=floor)
        for gx in range(0,80,20):
            px=i*80+(gx-n*4)%80; d.line([(px,50),(px,54)],fill=ln)
        c.alpha_composite(run(n/10).crop((0,24,80,80)),(i*80,0))
    frames.append(up(c,7).convert('RGB'))
frames[0].save('small_run.gif',save_all=True,append_images=frames[1:],duration=70,loop=0)
frames[0].save('small_run_frame.png')
