from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
import sys
b=Path(sys.argv[1]);icon=Image.open('native/pigeon.png')
for w,h,n,x in [(400,240,'upper',96),(128,48,'icon',44)]:
 im=Image.new('RGB',(w,h),'#361958')
 draw=ImageDraw.Draw(im)
 def label(t,y,size,c):
  draw.text((w//2 if w==400 else 86,y),t,font=ImageFont.truetype('C:/Windows/Fonts/trebucbd.ttf',size),anchor='mm',fill=c)
 pic=icon.resize((x,x),Image.Resampling.LANCZOS)
 if w==400:
  for i in range(10,w,20):
   for j in range(10,h,20):draw.ellipse((i,j,i+1,j+1),fill='#573375')
  im.paste(pic,(152,24),pic)
  label('Pidge',145,40,'white');label('Buddies  /  Lobby  /  Messages',181,15,'#bdf6ed');label('X  Options      L / R  Size      B  Back',215,13,'white')
  (b/'upper.h').write_text('static const unsigned short art[]={'+','.join(str((r>>3)<<11|(g>>2)<<5|(bl>>3)) for r,g,bl in im.getdata())+'};')
 else:
  im.paste(pic,(1,2),pic);label('Pidge',21,24,'white');label('MESSENGER',39,10,'#c9fff9')
 im.save(b/(n+'.png'))

