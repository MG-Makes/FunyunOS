from anim import *
from PIL import ImageFont
F=[('Normal','normal'),('Blink','blink'),('Happy','happy'),('Fast','speed'),('Hearts','heart')]
c=Image.new('RGBA',(52*5*8,52*8),(122,84,104,255))
for i,(label,e) in enumerate(F):
    c.paste(Image.new('RGBA',(416,416),(122,84,104,255)),(i*416,0))
    one=standing(eyes=e).crop((14,28,66,80)).resize((416,416),Image.NEAREST)
    c.alpha_composite(one,(i*416,0))
    ImageDraw.Draw(c).text((i*416+150,20),label,fill=W,font=ImageFont.load_default(size=34))
c.convert('RGB').save('faces.png')
