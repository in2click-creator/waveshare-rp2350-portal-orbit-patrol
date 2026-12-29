from pathlib import Path
import numpy as np
import base64,sys
root=Path(__file__).parent
if len(sys.argv)>1:
 raw=base64.b64decode(Path(sys.argv[1]).read_text().split("atob('")[1].split("'")[0])
 (root/'v18.bin').write_bytes(raw[262144:9*262144])
a=np.frombuffer((root/'v18.bin').read_bytes(),dtype=np.uint8).reshape(8,512,512)
with (root/'maps.h').open('w') as f:
 def emit(name,arr,typ='unsigned char'):
  print('static const',typ,name+'['+str(arr.size)+']={',file=f)
  for line in arr.reshape(-1,arr.shape[-1]):print(','.join(map(str,line))+',',file=f)
  print('};',file=f)
 emit('biomes',a)
 y,x=np.indices((241,241))
 emit('altitude',np.sqrt(np.maximum(0,57600-x*x-y*y)).round().astype(int))
 y,x=(np.indices((1024,1024))-512)/240
 u=x*.966-y*.259
 for deg in [21,7]:
  v=(y*.966+x*.259)/np.sin(np.radians(deg))
  s=np.hypot(u,v);h=v*np.cos(np.radians(deg))
  dot=-.87*x+.493*h
  show=(s>1.18)&(s<2.12)&((s<1.69)|(s>1.76))&(abs(s-1.94)>.014)&((x*x+y*y>1)|(h>0))
  light=np.where((dot<0)&(s*s-dot*dot<1),.16,1)*(.77+.11*np.sin(s*220)+.1*np.cos(s*81))
  col=np.where(s<1.4,0x9c7961,np.where(s<1.7,0xffdda4,0xd9bfa7))
  rgb=sum(((((col>>shift)&255)*light).astype(int)>>r)<<b for shift,r,b in [(16,3,11),(8,2,5),(0,3,0)])
  # Deduplicate the palette; crop the unused horizontal rows.
  colors,idx=np.unique(np.where(show,rgb,0)[256:768],return_inverse=True)
  emit('colors'+str(deg),colors,'unsigned short')
  emit('ring'+str(deg),idx.reshape(512,1024),'unsigned short' if len(colors)>256 else 'unsigned char')
  print(deg,len(colors),abs(y[show]).max())
