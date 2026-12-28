import subprocess as sp,concurrent.futures,pathlib,os,sys
P=pathlib.Path
src=P('G:/Codex/Cache/PocketV3/mbedtls-3.6.8')
for w in ['wii','3ds']:
 dst=P('G:/Codex/Builds/TamaDesk-and-Friends')/w/'tls'
 dst.mkdir(exist_ok=True)
 tool='C:/devkitPro/'+('devkitPPC/bin/powerpc-eabi-' if w=='wii' else 'devkitARM/bin/arm-none-eabi-')
 flags=('-DGEKKO -mrvl -mcpu=750 -meabi -mhard-float' if w=='wii' else '-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -D__3DS__').split()
 def compile(f):
  obj=dst/(f.stem+'.o')
  if not obj.exists():sp.run([tool+'gcc','-Os','-D_POSIX_VERSION=200809L','-ffunction-sections','-fdata-sections',*flags,'-I'+str(src/'include'),'-I'+str(src/'library'),'-I'+str(src/'3rdparty/everest/include'),'-I'+str(src/'3rdparty/p256-m'),'-I'+str(src/'3rdparty/p256-m/p256-m'),'-I'+str(P(__file__).parent),'-DMBEDTLS_USER_CONFIG_FILE="tls_config.h"','-c',str(f),'-o',str(obj)],check=True)
 with concurrent.futures.ThreadPoolExecutor(6) as pool:list(pool.map(compile,list((src/'library').glob('*.c'))))
 sp.run([tool+'ar','rcs',str(dst/'libfriends.a'),*map(str,dst.glob('*.o'))],check=True)
