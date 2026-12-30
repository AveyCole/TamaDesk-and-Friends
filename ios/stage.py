"""Prepare an isolated Apple build tree. Run from the repository root."""
import sys,shutil,zipfile,plistlib,re
from pathlib import Path
out=Path(sys.argv[1])
assets=Path(sys.argv[2])
z=Path(sys.argv[3])
def put(f,data):
 p=out/f
 p.parent.mkdir(parents=True,exist_ok=True)
 p.write_bytes(data if isinstance(data,bytes) else data.encode())
def copy(f):
 put(f,Path(f).read_bytes())
for f in ['desktop-models.csv','editions.c','editions.h','mini.c','mini_alu.inc','ura.c','extended/smart_bridge.c','mac/core.c','mac/models.h','3ds/s1port.c','3ds/s1writer.h','3ds/v3_lid.h','wii/color.c','pocket.c','v3cpu.c','v3cpu.h','v3lcd.inc','v3ops.inc','v3segments.h','v3symbols.h','LICENSE','LICENSE-tamaemu.txt','extended/NOTICE.md','models.csv','photo-sources.txt','shell-sources.txt','ios/Tama.m','ios/build.sh']:
 copy(f)
for folder in ['v7','extended/smart','3ds/s1','wii/t18','classic','extended/mix','extended/pix','extended']:
 for f in (Path(folder).rglob('*') if folder.startswith('extended/') else Path(folder).iterdir()):
  if f.is_file() and (f.suffix in ('.c','.h','.inc','.inl') or f.name.startswith('LICENSE')) and f.name not in ['smart_bridge.c','ref.c']:copy(f)
for f in Path('android/assets').glob('*.jpg'):put('Art/'+f.name,f.read_bytes())
for f in ['unzip.c','unzip.h','ioapi.c','ioapi.h','crypt.h']:
 put('vendor/minizip/'+f,(z/'contrib/minizip'/f).read_bytes())
put('vendor/zlib-notice.txt',(z/'README').read_bytes())
put('AppIcon.png',Path("android/res/drawable/pocket.png").read_bytes())
with zipfile.ZipFile(assets) as kit:
 for name in kit.namelist():
  if name.startswith('TamaDesk.app/Contents/Resources/') and name.endswith(('.png','layout.js')):
   put('Art/'+Path(name).name,kit.read(name))
assert len(list((out/'Art').glob('v*.png')))==39
html=Path('mac/index.html').read_text(encoding='utf8')
html=html.replace('<head>','<head><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">')
html=html.replace('</style>',Path('ios/mobile.css').read_text(encoding='utf8')+'</style>')
html=re.sub('<input id="file"[^>]+>','',html)
put('Art/index.html',html)
js=Path('mac/app.js').read_text(encoding='utf8')
js=js[:js.index('let sizeChoice=')]
js=js[:js.index('document.ondragover')]+js[js.index('function missing()'):]
js=js[:js.index(" if(!model)btn(m,'Care alerts")]+js[js.index(" btn(m,'Choose a Tama'"):]
js=js.replace(" btn(m,'Friends',()=>{stop();friends()});","")
js=js.replace("btn(m,'Close',()=>post('Q'),'pink')","btn(m,'Back to play',()=>m.remove(),'pink')")
js=js.replace(" btn(h,'−',()=>post('M'));btn(h,'×',()=>post('Q'));"," ")
js=js.replace(" for(let [txt,fn] of [['♥ Friends',friends],['＋ Import',()=>post('O')]])h.insertBefore(btn(h,txt,fn),h.children[h.children.length-3]);"," btn(h,'＋ Import',()=>post('O'));")
js=js.replace("TamaDesk","Tama").replace("post('D')","void 0").replace("paired=waitingIR=false;","").replace("if(paired)return;","").replace("paired=false;","")
js=js.replace("post('A'+Number(!model&&localStorage.careV3==='1'));","")
js=js.replace("if(!has(mask,i))b.title='Import your ROM to play';","if(!has(mask,i)){b.classList.add('unloaded');b.title='Import your ROM to play'}")
js=js.replace("if(!running||paused||waiting||","if(frozen||!running||paused||waiting||")
js=js.replace("if(!running)return;\n if(!paused&&!muted","if(!running)return;\n if(!frozen&&!paused&&!muted")
js=js.replace("if(!running||paused||muted","if(frozen||!running||paused||muted")
js=js.replace("function missing(){","function missing(){running=waiting=false;")
js=js.replace("canvas.onpointerup=canvas.onpointercancel=()=>keys=0;","canvas.onpointerup=canvas.onpointercancel=()=>keys=0;")
js+=Path('ios/mobile.js').read_text(encoding='utf8')
assert 'friends()' not in js and 'btn(h,' in js and 'post(' in js
put('Art/app.js',js)
put('.github/workflows/ios.yml',Path('ios/build.yml').read_bytes())
put('.gitignore','/build/\n')
put('Info.plist',plistlib.dumps(dict(CFBundleIdentifier='org.pocketv3.tama.mobile',CFBundleName='Tama',CFBundleDisplayName='Tama',CFBundleExecutable='Tama',CFBundlePackageType='APPL',CFBundleShortVersionString='3.6.6',CFBundleVersion='366',CFBundleInfoDictionaryVersion='6.0',CFBundleDevelopmentRegion='en',MinimumOSVersion='15.0',UIDeviceFamily=[1,2],LSRequiresIPhoneOS=True,CFBundleSupportedPlatforms=['iPhoneOS'],UILaunchScreen={},UIRequiresFullScreen=True,UIUserInterfaceStyle='Light',UISupportedInterfaceOrientations=['UIInterfaceOrientationPortrait','UIInterfaceOrientationLandscapeLeft','UIInterfaceOrientationLandscapeRight','UIInterfaceOrientationPortraitUpsideDown'],CFBundleIcons=dict(CFBundlePrimaryIcon=dict(CFBundleIconFiles=['Icon60'])),**{'CFBundleIcons~ipad':dict(CFBundlePrimaryIcon=dict(CFBundleIconFiles=['Icon60','Icon76','Icon83.5']))})))
for f in out.rglob('*'):
 if not f.is_file() or '.git' in f.parts:continue
 assert f.suffix.lower() not in ['.bin','.sav','.p12','.pem','.key','.ipa','.apk','.zip'],f
 assert not any(v in f.read_bytes().lower() for v in [b'.ts.net',b':/users/',bytes([58,92])+b'users'+bytes([92])]),f
print('Reviewed staging tree',out)
