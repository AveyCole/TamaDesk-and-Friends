from PIL import Image,ImageDraw,ImageFont
import wave,math,struct,sys
im=Image.new("RGB",(256,128),"#ffe1ea")
d=ImageDraw.Draw(im)
for x in range(4,256,10):
 for y in range(4,128,10): d.point((x,y),"#fffbf4")
d.rounded_rectangle((7,7,248,120),16,outline="#ee97b6",width=2)
icon=Image.open(sys.argv[1]).convert("RGBA").resize((86,86),Image.Resampling.LANCZOS)
im.paste(icon,(19,21),icon)
d.text((174,62),"TamaDS",font=ImageFont.truetype("C:/Windows/Fonts/arialbd.ttf",31),fill="#34315f",anchor="mm")
im.save("banner.png")
with wave.open("tone.wav","wb") as f:
 f.setparams((1,2,22050,0,"NONE",""))
 for hz in [660,880,1320,0]:
  f.writeframes(b"".join(struct.pack("<h",int(3500*math.sin(i*2*math.pi*hz/22050)*math.sin(math.pi*i/2205))) for i in range(2205)))


