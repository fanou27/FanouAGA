# FanouAGA - Le Terrier : fabrique le décor (scene.png, 320 x 256) ; make le convertit en scene.fai.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT. Le coyote (coyote.png, 60 x 43) est de Fanou.
# Décor du Terrier : nuit du désert, lune, le coyote de Fanou (pixel art x2) sur son rocher,
# et le cadre du panneau de droite (le programme y écrit la liste et la description).
import cairocffi as cairo, random, os, sys
ici=os.path.dirname(os.path.abspath(__file__))
sortie=sys.argv[1] if len(sys.argv)>1 else 'scene.png'
from PIL import Image, ImageDraw, ImageFont
S=4
surf=cairo.ImageSurface(cairo.FORMAT_RGB24,320*S,256*S); c=cairo.Context(surf); c.scale(S,S)
g=cairo.LinearGradient(0,0,0,215)
for t,col in [(0,(0.03,0.04,0.14)),(0.45,(0.13,0.08,0.30)),(0.75,(0.48,0.17,0.34)),(0.92,(0.90,0.42,0.20)),(1,(0.98,0.68,0.34))]: g.add_color_stop_rgb(t,*col)
c.set_source(g); c.rectangle(0,0,320,256); c.fill()
random.seed(3)
for i in range(60):
    x,y=random.uniform(0,152),random.uniform(30,130)
    c.set_source_rgba(1,1,0.95,random.uniform(0.45,1)); c.arc(x,y,random.choice([0.4,0.5,0.7]),0,7); c.fill()
mx,my,mr=96,82,30
for k in range(12,0,-1):
    c.set_source_rgba(1,0.95,0.8,0.03); c.arc(mx,my,mr+k*3,0,7); c.fill()
rg=cairo.RadialGradient(mx-8,my-8,4,mx,my,mr); rg.add_color_stop_rgb(0,1,0.98,0.9); rg.add_color_stop_rgb(1,0.93,0.85,0.66)
c.set_source(rg); c.arc(mx,my,mr,0,7); c.fill()
for (dx,dy,rr) in [(-9,-6,5.5),(8,9,4),(11,-11,2.8),(-3,13,3.2)]:
    c.set_source_rgba(0.80,0.71,0.54,0.45); c.arc(mx+dx,my+dy,rr,0,7); c.fill()
def poly(pts,col):
    c.set_source_rgb(*col); c.move_to(*pts[0]); [c.line_to(*p) for p in pts[1:]]; c.close_path(); c.fill()
poly([(0,215),(0,192),(24,190),(32,182),(70,182),(78,192),(130,194),(150,199),(185,197),(190,186),(240,184),(250,195),(320,197),(320,215)],(0.30,0.12,0.22))
poly([(0,256),(0,210),(60,206),(120,212),(200,208),(260,213),(320,210),(320,256)],(0.13,0.06,0.12))
c.set_source_rgb(0.09,0.04,0.09); c.set_line_cap(cairo.LINE_CAP_ROUND)
for (x,y,h) in [(140,212,22)]:
    c.set_line_width(4.5); c.move_to(x,y); c.line_to(x,y-h); c.stroke(); c.set_line_width(3.2)
    c.move_to(x,y-h*0.45); c.curve_to(x-8,y-h*0.45,x-8,y-h*0.55,x-8,y-h*0.78); c.stroke()
    c.move_to(x,y-h*0.6); c.curve_to(x+7,y-h*0.6,x+7,y-h*0.7,x+7,y-h*0.88); c.stroke()
# rocher
c.set_source_rgb(0.08,0.035,0.08)
c.move_to(0,256); c.line_to(0,226); c.curve_to(20,218,40,214,62,213); c.curve_to(86,212,106,214,120,220)
c.curve_to(132,226,140,238,146,256); c.close_path(); c.fill()
# panneau de droite : fond assombri et liseré orange
def rond(x,y,w,h,r):
    c.new_sub_path(); c.arc(x+w-r,y+r,r,-1.5708,0); c.arc(x+w-r,y+h-r,r,0,1.5708); c.arc(x+r,y+h-r,r,1.5708,3.1416); c.arc(x+r,y+r,r,3.1416,4.7124); c.close_path()
rond(155,5,160,246,6); c.set_source_rgba(0.02,0.02,0.07,0.62); c.fill_preserve()
c.set_source_rgb(0.94,0.54,0.14); c.set_line_width(1.0); c.stroke()
c.set_source_rgba(0.94,0.54,0.14,0.6); c.set_line_width(0.8); c.move_to(161,168.5); c.line_to(309,168.5); c.stroke()
surf.write_to_png(sortie+'.4x.png')
im=Image.open(sortie+'.4x.png').resize((320,256),Image.LANCZOS).convert('RGBA')
# le coyote de Fanou, x2, debout sur le rocher
coy=Image.open(os.path.join(ici,'coyote.png')); coy=coy.resize((coy.width*2,coy.height*2),Image.NEAREST)
im.alpha_composite(coy,(16,214-coy.height+2))
# titre
d=ImageDraw.Draw(im); F='/usr/share/fonts/truetype/dejavu/'
f1=ImageFont.truetype(F+'DejaVuSans-Bold.ttf',22); f2=ImageFont.truetype(F+'DejaVuSans.ttf',9)
for dx,dy in [(1,1),(2,2)]: d.text((10+dx,6+dy),'Le Terrier',font=f1,fill=(20,8,24))
d.text((10,6),'Le Terrier',font=f1,fill=(240,150,40))
d.text((11,32),'les trouvailles du coyote',font=f2,fill=(230,210,180))
im.convert('RGB').save(sortie)

os.remove(sortie+'.4x.png')
