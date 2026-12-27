from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
font_path='/usr/share/fonts/google-noto-vf/NotoSans[wght].ttf'
font=ImageFont.truetype(font_path,15);small=ImageFont.truetype(font_path,11);bold=ImageFont.truetype(font_path,19)
phases=['Cuenta atrás','Reversa · luces','Giro por parejas · luces','Saludo por parejas','Mirando al frente','Saludo al público','Solos I · O · T · corazón','Regreso a la fila · luces','Relevo I · O · T · corazón','Final · respiración','I · O · T · corazón']
colors=[(0,205,232),(56,224,140),(255,173,40),(255,49,110)];frames=[]
for line in Path('build/validation/demo-2026-11-21/preview-frames.txt').read_text().splitlines():
 values=list(map(int,line.split()));time,phase=values[:2]
 canvas=Image.new('RGB',(800,250),(12,18,29));draw=ImageDraw.Draw(canvas)
 draw.text((24,12),'DEMO  /  I · O · T · corazón',font=bold,fill=(240,245,255))
 draw.text((24,42),phases[phase],font=font,fill=(160,182,209))
 draw.text((545,20),'Simulación · matrices y brillo',font=small,fill=(136,153,176))
 for r,color in enumerate(colors):
  brightness=values[2+r*9];pixels=values[3+r*9:11+r*9];x=24+r*194
  draw.rounded_rectangle((x,78,x+170,220),radius=14,fill=(20,29,44),outline=(46,59,78))
  scale=.22+.78*brightness/14
  for yy,row in enumerate(pixels):
   for xx in range(8):
    lit=bool(row&(128>>xx));rgb=tuple(int(c*scale) for c in (150,220,245)) if lit else (30,39,54)
    px=x+35+xx*13;py=89+yy*13;draw.rounded_rectangle((px,py,px+9,py+9),radius=2,fill=rgb)
  draw.text((x+58,198),f'BB-00{r+1}',font=small,fill=(192,204,220))
 draw.rounded_rectangle((24,235,776,238),radius=2,fill=(38,51,69))
 draw.rounded_rectangle((24,235,24+int(752*time/61400),238),radius=2,fill=(56,224,140))
 frames.append(canvas)
frames[0].save('output/playwright/demo-matrices.gif',save_all=True,append_images=frames[1:],duration=150,loop=0,optimize=True)
frames[180].save('output/playwright/demo-matrices-frame.png')
print('Rendered',len(frames),'frames from the compiled choreography.')
