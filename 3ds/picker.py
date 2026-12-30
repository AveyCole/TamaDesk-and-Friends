from PIL import Image,ImageDraw,ImageFont
from struct import pack
from pathlib import Path
titles=['Connection V3', 'ON Fairy', 'ON Magic', 'ON Wonder Garden', 'Meets Fairy JP', 'Meets Magic JP', 'Meets Fantasy JP', 'Meets Pastel JP', 'Meets Sanrio JP', 'Meets Sweets JP', 'Meets Fairy EN', 'Meets Magic EN', 'Meets Fantasy EN', 'Meets Pastel EN', 'Meets Sanrio EN', 'Meets Sweets EN', 'Original P1 EN', 'P’s EN', '4U+ EN', '4U EN', 'iD EN', 'iD L EN', 'Plus Color EN', 'Hexagon EN', 'P’s JP', '4U+ JP', '4U JP', 'iD JP', 'iD L JP', 'Plus Color JP', 'Princess Spacy JP', 'iD L 15th JP', 'iD Lovely Melody JP', 'P1 JP', 'P2 JP', 'Angel JP', 'Mothra JP', 'Morino JP', 'Umino JP', 'Genjintch JP', 'TamaOtch JP', 'Yasashii JP',"m!x 20th","m!x Dream 1","m!x Dream 2","m!x Gift","m!x Melody","m!x Sanrio","m!x Spacy","Pix Wave 2","Pix Party"]
titles[4:16]=titles[10:16]+titles[4:10]  # display order only, see library_order.h
titles += ['P2 US', 'P1 Oyajitchi EN', 'P1 Bill EN', 'P2 V1 EN', 'P2 V2 EN', 'P1 Card Match EN', 'P1 Grave + Cards EN', 'P1 Card Match JP', 'P2 V1 Slots EN', 'P2 V2 Slots EN', 'P2 V1 Slots JP', 'Angel EN', 'Mothra EN', 'Morino EN', 'Umino EN', 'Genjintch EN', 'TamaOtch EN', 'Tama-Go', 'Tamagotchi Friends', 'Uratama JP', 'Mini 2017']
assert len(titles)==72
with open('romfs/picker.rgb','wb') as f:
 for page in range(9):
  for active in range(3):
   im=Image.new('RGB',(320,240),'#a6e9e1')
   d=ImageDraw.Draw(im)
   for i,title in enumerate(titles[page*8:page*8+8]):
    x=i//4*160;y=i%4*48
    d.rounded_rectangle((x+3,y+3,x+156,y+44),10,fill=['#fffcf0','#ffd25d','#c9dddd'][active])
    d.text((x+80,y+23),title,font=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',12 if len(title)>16 else 14),anchor='mm',fill='#34315f' if active!=2 else '#617c84')
   for x,t in [(42,'L  <'),(160,'Page %d / 9'%(page+1)),(278,'>  R')]:
    d.rounded_rectangle((x-38 if x!=160 else 88,197,x+38 if x!=160 else 232,235),10,fill='#ffe1ea')
    d.text((x,215),t,font=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',16),anchor='mm',fill='#34315f')
   for x in range(320):
    for y in reversed(range(240)):
     r,g,b=im.getpixel((x,y))
     f.write(pack('<H',(r>>3)<<11|(g>>2)<<5|(b>>3)))

ink='#34315f';milk='#fffcf0';pink='#ffe1ea';mint='#a6e9e1'
def label(x,y,s,size,c=ink):
 d.text((x,y),s,font=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',size),anchor='mm',fill=c)
def box(x,y,w,h,r,c):
 d.rounded_rectangle((x,y,x+w-1,y+h-1),r,fill=c)
def sheet(w,h,c):
 global im,d
 im=Image.new('RGB',(w,h),c);d=ImageDraw.Draw(im)
def emit():
 for x in range(im.width):
  for y in reversed(range(im.height)):
   r,g,b=im.getpixel((x,y))
   f.write(pack('<H',(r>>3)<<11|(g>>2)<<5|(b>>3)))
with open('romfs/ui.rgb','wb') as f:
 for message in ['Tap a model to play','BIN or ZIP in /TamaROMs/','Could not open this ROM']:
  sheet(400,240,mint)
  for y in range(0,240,16):
   for x in range(y%32,400,32):box(x,y,3,3,1,'#edfff6')
  box(22,20,356,208,24,'#67bebe');box(22,14,356,208,24,milk)
  box(30,22,340,77,20,pink)
  mascot=Image.open(Path(__file__).parent/'art/mametchi.png').convert('RGBA').resize((78,78),Image.Resampling.LANCZOS)
  im.paste(mascot,(54,21),mascot)
  label(222,57,'TamaDS',36)
  for x,y in [(47,46),(337,70),(315,40)]:
   box(x-5,y-1,11,3,1,'#eb7293');box(x-1,y-5,3,11,1,'#eb7293')
  label(200,121,message,19)
  label(200,150,'L / R   Pages     •     START   Menu',14,'#546182')
  box(36,173,328,36,16,'#e6defb')
  label(118,190,'X   Import ROMs',14);label(270,190,'Y  B  A   Play',14)
  emit()
 sheet(320,240,mint)
 label(160,34,'TamaDS',25)
 for i,t in enumerate('YBA'):
  box(10+104*i,74,92,96,26,'#67bebe')
  box(10+104*i,70,92,96,26,[pink,milk,'#ffdf86'][i]);label(56+104*i,115,t,30)
 label(160,205,'START   Menu',15)
 emit()
 for s in ['Paused','Muted','IR RX','IR Link','LED OK','Save !','IR err','LED --']:
  sheet(58,22,'#221e38');box(0,0,58,22,9,'#ffdf86' if s in ['Save !','IR err'] else pink)
  label(29,10,s,12);emit()



with open('romfs/start.rgb','wb') as f:
 for title in ['TamaDS','Exit TamaDS?','Save failed']:
  sheet(320,240,mint)
  for y in range(0,240,15):
   for x in range(y%30,320,30):box(x,y,3,3,1,milk)
  box(15,11,290,224,24,'#67bebe');box(15,6,290,224,24,milk)
  box(23,12,274,40,18,pink)
  icon=mascot.resize((34,34),Image.Resampling.LANCZOS);im.paste(icon,(39,15),icon)
  label(166,31,title,21)
  label(160,213,'A  Choose       B  Back       ↑ ↓  Scroll',13)
  emit()
 items=['Resume','Sound     On','Sound     Off','Bezel     Pink','Bezel     Mint','Bezel     Lavender','Bezel     Cream','Bezel     Off','Switch Tama','Save & exit','Cancel','Exit','IR     Off','IR     Receive','IR     Link','Calibrate IR','Invert IR     Off','Invert IR     On','Save now','Saved','Shell     Buttons']+['Shell     %02d / 39'%(n+1) for n in range(39)]+['Shell     1 / 2','Shell     2 / 2']
 for active in range(2):
  for i,t in enumerate(items):
   sheet(264,29,milk);box(0,1,264,27,13,'#ffda79' if active else '#dcf5f2')
   label(132,14,t,15)
   if i in [1,2,3,4,5,6,7,12,13,14,16,17] or i>=20:
    label(18,13,'‹',20);label(246,13,'›',20)
   emit()

