from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import sys
src=Path(__file__).resolve().parents[1]
im=Image.new('RGB',(640,480),'#fff4da')
d=ImageDraw.Draw(im)
def font(name,size):return ImageFont.truetype(str(src/'android/assets'/(name+'-Regular.ttf')),size)
def text(x,y,s,size,brand=False):
 d.text((x,y),s,font=font('YesevaOne' if brand else 'Sarabun',size),fill='#19365b',anchor='lm')
pic=Image.open(src/'native/pigeon.png').convert('RGBA').resize((44,44),Image.Resampling.LANCZOS)
im.paste(pic,(40,32),pic)
text(96,51,'Pidge',32,True)
d.rounded_rectangle((40,100,599,187),18,'#f5c34d')
text(66,141,'Lobby',32,True)
text(394,143,'Join everyone   ›',23)
text(42,434,'A   Open     B   Back',19)
text(298,434,'1   Find buddy       +   Keyboard',19)
im=im.resize((320,240),Image.Resampling.LANCZOS)
pixels=[(r>>3)<<11|(g>>2)<<5|(b>>3) for r,g,b in im.getdata()]
Path(sys.argv[1],'card_art.h').write_text('static const unsigned short cardArt[]={'+','.join(map(str,pixels))+'};\n')
