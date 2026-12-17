from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
src=Path('/usr/share/fonts/truetype/artifacts')
im=Image.new('L',(2048,1024))
draw=ImageDraw.Draw(im)
names=['inter/Inter_700Bold','oswald/Oswald_700Bold']
chars=''.join(chr(i) for i in range(32,127))+''.join(chr(i) for i in range(1040,1104))+'Ёё×∞•—→'
x,y,rh=4,4,0
with open('build/font.h','w') as f:
 print('struct Glyph{int x,y,w,h,top,adv;};const Glyph glyphs[2][%d]={'%len(chars),file=f)
 for k,n in enumerate(names):
  font=ImageFont.truetype(str(src/(n+'.ttf')), [42,88][k])
  print('{',file=f)
  for ch in chars:
   l,t,r,b=font.getbbox(ch,anchor='ls')
   w,h=r-l+4,b-t+4
   if x+w>=2048:x=4;y+=rh+3;rh=0
   draw.text((x+2-l,y+2-t),ch,font=font,fill=255,anchor='ls')
   print('{%d,%d,%d,%d,%d,%d},'%(x,y,w,h,t-2,round(font.getlength(ch))),file=f)
   x+=w+3;rh=max(h,rh)
  print('},',file=f)
 print('};',file=f)
 assert y+rh<1024,(y,rh)
draw.rectangle((0,0,2,2),255)
Path('build/atlas.bin').write_bytes(im.tobytes())
