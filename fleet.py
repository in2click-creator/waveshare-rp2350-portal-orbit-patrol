import json,math
from pathlib import Path
meshes=json.loads(Path("fleet.json").read_text())[0]
def mean(v):return [sum(c)/len(v) for c in zip(*v)]
def sub(x,y):return [i-j for i,j in zip(x,y)]
def cross(a,b):return [a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3)]
def refine(mesh):
 v,t=mesh;V=v.copy();T=t.copy();start=0;idx=0;panels=[]
 def point(p):
  V.append(list(map(round,p)));return len(V)-1
 def join(a,b,m):
  for j in range(len(a)):
   T.extend([[a[j-1],a[j],b[j],m],[a[j-1],b[j],b[j-1],m]])
 while idx<len(t):
  n=t[idx][2]-start-1
  assert n>=4
  pos=idx
  while pos<len(t) and t[pos][2]==t[pos][0]+n+1: pos+=2*n
  end=start+n+(pos-idx)//2
  m=t[idx][3]
  if m==5:
   edge=list(range(end-n,end));center=mean(v[end-n:end])
   for scale,z,mat in [(1.15,10,1),(1.04,38,0),(.79,38,1),(.64,4,1)]:
    loop=[point([center[0]+(x-center[0])*scale,center[1]+(y-center[1])*scale,w+z]) for x,y,w in v[end-n:end]]
    join(edge,loop,mat);edge=loop
  if m<=2:
   for j in range(idx,pos,2):
    a,b,c,_=t[j];d=t[j+1][2];ids=[a,b,c,d]
    p=[v[k] for k in ids];mid=mean(p)
    axis=mean(v[start+(a-start)//n*n:start+(a-start)//n*n+2*n])
    normal=cross(sub(p[2],p[0]),sub(p[3],p[1]))
    area=math.hypot(*normal)
    if area<5000:continue
    sign=1 if sum(x*y for x,y in zip(normal,sub(mid,axis)))>0 else -1
    norm=[sign*x/area for x in normal]
    panels.append((area*(3 if m==2 else 1),ids,p,mid,norm,m,j))
  idx=pos+2*(n-2);start=end
 assert start==len(v)
 budget=580
 for area,ids,p,mid,norm,m,j in sorted(panels,reverse=True):
  if len(T)+8>budget:break
  height=min(20,math.sqrt(area)*.045)
  # Inset and raise each selected panel, keeping original perimeter
  inner=[point([a+(b-a)*(.84 if m==2 else .91)+height*c for a,b,c in zip(mid,q,norm)]) for q in p]
  join(ids,inner,1 if m==2 else m)
  a,b,c,d=inner;T[j]=[a,b,c,m];T[j+1]=[a,c,d,m]
 print(len(V),len(T))
 return V,T
hi=[refine(m) for m in meshes]

ports=[]
for v,t in json.load(open('fleet.json'))[0]:
 a=[]
 for i,j,k,m in t:
  if m==5:
   x=set([i,j,k]);b=[g for g in a if g&x]
   for g in b:x|=g;a.remove(g)
   a.append(x)
 row=[]
 for g in a:
  z=max(v[i][2] for i in g)
  end=[v[i] for i in g if v[i][2]==z]
  row.append([sum(k)/len(end)/1000 for k in zip(*end)]+[(max(k)-min(k))/2000 for k in list(zip(*end))[:2]])
 ports.append(row)

with open('fleet.h','w') as f:
 for tag,group in [('base',meshes),('detail',hi)]:
  for i,(v,t) in enumerate(group):
   assert len(t)<=600 and len(v)<=350 and all(max(a[:3])<len(v) for a in t)
   for typ,key,data in [('int16_t','v',v),('uint16_t','t',t)]:
    print('static const %s %s%s%d[][%d]={'%(typ,tag,key,i,len(data[0])),file=f)
    for a in data: print('{'+','.join(map(str,a))+'},',file=f)
    print('};',file=f)
  print('static const Mesh '+tag+'[]={',file=f)
  for i,(v,t) in enumerate(group):print('{%sv%d,%st%d,%d,%d},'%(tag,i,tag,i,len(v),len(t)),file=f)
  print('};',file=f)
 print('static const int16_t jets[12][3][5]={',file=f)
 for a in ports:
  print('{'+','.join('{'+','.join(str(round(x*1000)) for x in b)+'}' for b in a)+'},',file=f)
 print('};',file=f)
