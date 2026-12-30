from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
import sys
out=Path(sys.argv[1])
ink='#34315f'; rose='#94305a'; cream='#fffcf0'
def text(x,y,t,size,color=ink,anchor='lm'):
 d.text((x,y),t,fill=color,font=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',size),anchor=anchor)
def box(x,y,w,h,r,c):
 d.rounded_rectangle((x,y,x+w-1,y+h-1),r,fill=c)
def star(x,y,c):
 for u,v in [(2,8),(5,4),(8,2)]:d.rectangle((x-u,y-v,x+u,y+v),fill=c)
im=Image.new('RGB',(640,480),'#a6e9e1');d=ImageDraw.Draw(im)
for y in range(0,480,24):
 for x in range(y%48,640,48):box(x,y,5,5,2,'#dbfaf0')
box(54,37,532,417,36,'#67bebe')
box(54,30,532,417,36,cream)
box(64,40,512,86,28,'#ffe1ea')
# LCD silhouette from the blue Connection in the supplied first shell sheet.
sprite=['00111000011100','01111100111110','01111111111110','01111111111110','01000000000010','10111000111001','10110100110101','10110100110101','10111000111001','01000011000010','00111111111100','00010000001000','00101000010100','00111000011100','00001011010000','00001100110000']
for y,line in enumerate(sprite):
 for x,c in enumerate(line):
  if c=='1':box(132+x*4,51+y*4,4,4,0,ink)
text(230,80,'WiiTama',46)
for x,y,c in [(100,74,'#e96697'),(489,95,'#e96697'),(520,66,'#f4ad22'),(112,98,'#f4ad22')]:star(x,y,c)
box(78,390,484,43,19,'#e6defb')
text(105,410,'\u25b2',21)
text(166,410,'\u25bc',21)
text(230,410,'A   Play',17)
text(435,410,'HOME   Exit',17)
text(321,410,'+   Fit TV',17)
bg=im
items=['Connection V3', 'ON Fairy', 'ON Magic', 'ON Wonder Garden', 'Meets Fairy', 'Meets Magic', 'Meets Fantasy', 'Meets Pastel', 'Meets Sanrio', 'Meets Sweets', 'Meets Fairy', 'Meets Magic', 'Meets Fantasy', 'Meets Pastel', 'Meets Sanrio', 'Meets Sweets', 'Original P1', 'P’s', '4U+', '4U', 'iD', 'iD L', 'Plus Color', 'Hexagon', 'P’s', '4U+', '4U', 'iD', 'iD L', 'Plus Color', 'Princess Spacy', 'iD L 15th', 'iD Lovely Melody', 'P1', 'P2', 'Angel', 'Mothra', 'Morino', 'Umino', 'Genjintch', 'TamaOtch', 'Yasashii',"m!x 20th","m!x Dream 1","m!x Dream 2","m!x Gift","m!x Melody","m!x Sanrio","m!x Spacy","Pix Wave 2","Pix Party"]
items += ['P2 US', 'P1 Oyajitchi EN', 'P1 Bill EN', 'P2 V1 EN', 'P2 V2 EN', 'P1 Card Match EN', 'P1 Grave + Cards EN', 'P1 Card Match JP', 'P2 V1 Slots EN', 'P2 V2 Slots EN', 'P2 V1 Slots JP', 'Angel EN', 'Mothra EN', 'Morino EN', 'Umino EN', 'Genjintch EN', 'TamaOtch EN', 'Tama-Go', 'Tamagotchi Friends', 'Uratama JP', 'Mini 2017']
assert len(items)==72
rows=[]
for active in range(2):
 for i,name in enumerate(items):
  im=Image.new('RGB',(484,50),cream);d=ImageDraw.Draw(im)
  box(0,2,484,46,17,'#ffd25d' if active else '#e0f6f3')
  text(52,23,name,24)
  if active:
   d.polygon([(17,16),(17,34),(32,25)],fill=rose)
  else:box(20,21,9,9,4,'#69b9b9')
  box(403,9,65,32,13,ink if active else '#c1e7e6')
  text(435,24,'PIX' if i>=49 else 'EN' if i<10 or 16<=i<24 else 'JP',18,cream if active else ink,'mm')
  rows.append(im)
atlas=Image.new('RGB',(640,480+50*len(rows)));atlas.paste(bg)
for i,r in enumerate(rows):atlas.paste(r,(0,480+i*50))
a=atlas.quantize(128,dither=Image.Dither.NONE)
pal=a.getpalette()
with (out/'menu.h').open('w') as f:
 f.write('static const unsigned char palette[][3]={'+','.join('{%d,%d,%d}'%tuple(pal[i:i+3]) for i in range(0,len(pal),3))+'};\n')
 f.write('static const unsigned char art[]={\n')
 for i in range(a.height):
  f.write(','.join(map(str,a.crop((0,i,640 if i<480 else 484,i+1)).getdata()))+',\n')
 f.write('};\n')



with (out/'fitart.h').open('w') as f:
 f.write('static const unsigned char cards[5][360*176]={\n')
 for side in range(5):
  im=Image.new('RGB',(360,176),'#34315f');d=ImageDraw.Draw(im)
  box(2,2,356,172,24,cream)
  text(180,23,'Fit your TV',25,ink,'mm')
  box(14,46,160,36,15,'#ffd25d' if side==0 else '#e0f6f3')
  box(186,46,160,36,15,'#ffd25d' if side==1 else '#e0f6f3')
  text(94,63,'1   Top left',18,ink,'mm')
  text(266,63,'2   Bottom right',18,ink,'mm')
  text(180,102,'Drag a corner with A or use D-pad' if side!=2 else 'Could not save to SD',19,ink if side!=2 else rose,'mm')
  text(180,141,'A   Save      B   Cancel      +   Reset',18,ink,'mm')
  if side>=3:
   box(2,2,356,172,24,cream)
   text(180,43,'Save failed' if side==3 else 'Could not load Tama',24,rose,'mm')
   text(180,88,'Check your SD card',20,ink,'mm')
   text(180,128,'Keeping your Tama open' if side==3 else 'Returning to the menu',18,ink,'mm')
  data=im.quantize(palette=a,dither=Image.Dither.NONE).tobytes()
  f.write('{\n')
  for i in range(0,len(data),360):f.write(','.join(map(str,data[i:i+360]))+',\n')
  f.write('},\n')
 f.write('};\n')



# Pack the lossless 3DS artwork for Wii's two-pixel YCbCr framebuffer.
with (out/'sides.h').open('w') as f:
 f.write('static const unsigned short themes[4][2][240][80]={\n')
 for tag in ('','1','2','3'):
  art=Image.open(Path(__file__).with_name('bezel'+tag+'.png')).convert('RGB')
  f.write('{\n')
  for left in [0,320]:
   f.write('{\n')
   for y in range(240):
    row=[]
    for x in range(left,left+80):
     r,g,b=art.getpixel((x,y))
     row.append(str(((r>>3)<<11)|((g>>2)<<5)|(b>>3)))
    f.write('{'+','.join(row)+'},\n')
   f.write('},\n')
  f.write('},\n')
 f.write('};\n')

# Settings card, composited over the paused LCD by settings.inc
values=[['Full','Safe','Large','Medium','Small'],['Off','Pink','Mint','Lavender','Cream','Full screen'],['On','Off'],['Off','On'],['A'],['A']]
labels=['Picture','Bezel','Sound','Pointer','Fit TV','Switch Tama']
im=Image.new('RGB',(400,376+40*sum(map(len,values))),'#00ff00')
d=ImageDraw.Draw(im)
box(0,0,400,376,36,'#eb82a6')
box(4,4,392,368,32,cream)
box(12,12,376,50,25,'#ffdbe8')
for x in (48,352):star(x,37,'#ed729a')
for i,line in enumerate(sprite):
 for j,c in enumerate(line):
  if c=='1':box(112+j*2,21+i*2,2,2,0,ink)
text(222,35,'Settings',29,ink,'mm')
text(200,324,'A  Choose      B / \u2212  Resume',19,rose,'mm')
text(200,350,'\u2190  Left     \u2191 \u2193  Middle     \u2192  Right',17,ink,'mm')
y=376
for label,opts in zip(labels,values):
 for v in opts:
  box(0,y,400,40,0,cream)
  box(0,y+2,360,36,17,'#d4f3ef')
  text(23,y+19,label,21)
  text(334,y+19,v,19,rose,'rm')
  y+=40
a=im.quantize(96,dither=Image.Dither.NONE)
pal=a.getpalette()
with (out/'settings.h').open('w') as f:
 f.write('static const unsigned char colorsUI[][3]={'+','.join('{%d,%d,%d}'%tuple(pal[i:i+3]) for i in range(0,len(pal),3))+'};\n')
 f.write('static const unsigned char settingsArt[][400]={\n')
 for i in range(a.height):f.write('{'+','.join(map(str,a.crop((0,i,400,i+1)).getdata()))+'},\n')
 f.write('};\n')

with (out/'status.h').open('w') as f:
 f.write('static const unsigned short status_pixels[2][34][256]={\n')
 for msg in ['Paused    •    B to resume','Asleep    •    Hold ↑ to wake']:
  im=Image.new('RGB',(256,34),'#000000');d=ImageDraw.Draw(im)
  box(0,0,256,34,17,rose);box(2,2,252,30,15,'#ffe1ea')
  text(128,16,msg,17,ink,'mm')
  f.write('{\n')
  for y in range(34):
   f.write('{'+','.join(str((r>>3)<<11|(g>>2)<<5|(b>>3)) for r,g,b in [im.getpixel((x,y)) for x in range(256)])+'},\n')
  f.write('},\n')
 f.write('};\n')
