from PIL import Image,ImageDraw,ImageFont
import sys
im=Image.new("RGB",(256,128),"#361958")
d=ImageDraw.Draw(im)
for x in range(4,256,10):
 for y in range(4,128,10): d.point((x,y),"#67427c")
d.rounded_rectangle((7,7,248,120),16,outline="#c29be5",width=2)
icon=Image.open(sys.argv[1]).convert("RGBA").resize((86,86),Image.Resampling.LANCZOS)
im.paste(icon,(19,21),icon)
d.text((174,53),"Pidge",font=ImageFont.truetype("C:/Windows/Fonts/arialbd.ttf",31),fill="#fff4fa",anchor="mm")
d.text((174,82),"MESSENGER",font=ImageFont.truetype("C:/Windows/Fonts/arialbd.ttf",11),fill="#bdf6ed",anchor="mm")
im.save("banner.png")

