import numpy as np
from PIL import Image
from pathlib import Path
rng=np.random.default_rng(2020)
def field(n):
 a=rng.normal(size=(n,2*n)).astype('f')
 return np.asarray(Image.fromarray(np.pad(a,2,mode='wrap')).resize((512+1024//n,256+1024//n),Image.Resampling.BICUBIC))[512//n:512//n+256,512//n:512//n+512]
y,x=np.indices((256,512))
a=field(4)+.48*field(8)+.24*field(16)+.14*field(32)+.064*field(64)
earth=np.where(a>.14,21+np.clip(a*10,0,20),np.clip(17+8*a,0,20))
earth=np.where(abs(y-128)+a*8>108,56+4*np.sin(a*4),earth)
c=field(8)+.55*field(16)+.32*field(32)+.19*field(64)
c=c[(y+(8*np.sin(x*np.pi/64+y*.05)).astype(int))%256,x]
cloud=np.clip((c-.13)*5,0,7)
y,x=np.indices((241,241))
def lon(r):return np.rint(np.arctan2(x,np.sqrt(np.maximum(0,r*r-x*x-y*y)))*256/np.pi)
with Path(__file__).with_name('globe.h').open('w') as f:
 for name,data in [('earth',earth),('vapour',cloud),('angles',lon(240)+256*lon(246)),('latitudes',np.arcsin(y[:,0:1]/240)*254/np.pi+256*np.floor(np.arcsin(y[:,0:1]/246)*254/np.pi))]:
  print('static const unsigned '+('char' if data.max()<256 else 'short')+' '+name+'[] = {',file=f)
  for line in data.astype(int): print(','.join(map(str,line))+',',file=f)
  print('};',file=f)
