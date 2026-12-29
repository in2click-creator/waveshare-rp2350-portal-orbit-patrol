const W=420,H=170, names=['PULSE','PLASMA','ION','SOLAR'], accents=[[255,40,52],[0,223,255],[183,77,255],[255,157,12]]
const sub=(a,b)=>a.map((v,i)=>v-b[i]),dot=(a,b)=>a.reduce((s,v,i)=>s+v*b[i],0),unit=a=>a.map(v=>v/Math.hypot(...a)),cross=(a,b)=>a.map((_,i)=>a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3])
function draw(m,time,turn,lag){
let pix=new Uint8ClampedArray(W*H*4),depth=new Float32Array(W*H).fill(-1e5)
function put(x,y,c){if(x<0||x>=W||y<0||y>=H)return;let k=4*(y*W+x);pix[k]=c[0]&248;pix[k+1]=c[1]&252;pix[k+2]=c[2]&248;pix[k+3]=255}
for(let y=0;y<H;y++)for(let x=0;x<W;x++)put(x,y,(x-210)**2+(y+70)**2>239**2?[8,16,24]:[0,0,8])
for(let i=1;i<32;i++){let x=i*149%420,y=i*i*113%146;if((x-210)**2+(y+70)**2<226**2)put(x,y,[90,145,185])}
for(let side of [-1,1]){
let t=time+(side==1?.29:0),L=unit([side*turn,.8,-.4]),B=unit([L[0],L[1]+.67,L[2]+.74])
function project([x,y,z]){
let f=1/(1-z*.0026),u=x*f,v=128+(.69*z-.65*y)*f
return [210+side*(v+u)*.707+lag,(v-u)*.707-70,.73*z+.68*y]}
function tri(a,b,c,mat){
let n=unit(cross(sub(b,a),sub(c,a)))
if(n[2]*.73+n[1]*.68<0)n=n.map(k=>-k)
let q=Math.max(0,dot(n,L)),spec=Math.pow(Math.max(0,dot(n,B)),18)
let color=Array.isArray(mat)?mat:[[[123,148,177],[54,79,104],[74,68,99],[212,211,182]][m],[27,38,53],[151,169,193],[9,14,24]][mat].map((k,i)=>Math.min(255,k*(.36+.85*q)+spec*(mat==1?70:180)+i*5))
let key=[...(Array.isArray(mat)?[0,0,0]:n.map(v=>Math.round(v*100))),Array.isArray(mat)?mat[0]:mat].join(',')
if(!map.has(key))map.set(key,map.size+1)
let id=map.get(key)
let A=project(a),D=project(b),C=project(c),U=sub(D,A),V=sub(C,A),d=U[0]*V[1]-U[1]*V[0]
if(Math.abs(d)<.001)return
for(let y=Math.max(0,Math.floor(Math.min(A[1],D[1],C[1])));y<=Math.min(H-1,Math.max(A[1],D[1],C[1]));y++)
for(let x=Math.max(0,Math.floor(Math.min(A[0],D[0],C[0])));x<=Math.min(W-1,Math.max(A[0],D[0],C[0]));x++){
let h=((x-A[0])*V[1]-(y-A[1])*V[0])/d,k=((y-A[1])*U[0]-(x-A[0])*U[1])/d
if(h<-.00001||k<-.00001||h+k>1.00001)continue
let z=A[2]+h*U[2]+k*V[2],i=y*W+x
if(z>depth[i]){depth[i]=z;ids[i]=id}
}}
function tube(x,y,r,h,steps,s=8){
let prev
for(let [z,f,col] of steps){
let pts=Array.from({length:s},(_,i)=>{let a=(i+.5)*Math.PI*2/s;return [x+r*f*Math.sin(a),y+h*f*Math.cos(a),z]})
if(prev)pts.forEach((v,i)=>{let j=(i+1)%s;tri(prev[i],prev[j],v,col);tri(v,prev[j],pts[j],col)})
prev=pts}}
let glow=f=>[5],wave=i=>0
let w=[21,30,26,27][m]
tube(0,0,w,18,[[40,.55],[53,1,1],[59,1,2],[63,.95,1],[92,1.3,0],[96,1.32,glow(.6)],[136,1.4,1]])
if(m===0){
tube(0,0,13,12,[[0,.7],[5,1,2],[10,1,glow(1)],[34,.9,1],[38,1.2,2],[56,1.25,0]])
for(let x of [-9,9])tube(x,10,4,4,[[12,.4],[22,1,2],[55,1,0]],4)
}else if(m===1){
tube(0,0,22,18,[[0,.6],[7,.94,2],[14,.94,1],[51,1,1]])
for(let i=0;i<3;i++){let z=14+i*12;tube(0,0,24,20,[[z,.88],[z+2,1,2],[z+7,1,0],[z+8,.94,1],[z+12,.94,[20+i]]])}
}else if(m===2){
for(let x of [-14,14]){tube(x,0,10,14,[[0,.2],[20,.85,2],[25,.9,glow(1)],[52,1,0],[64,1,1]])
tube(x*.53,6,3,4,[[12,.3],[22,1,glow(1.3)],[51,1,glow(.8)]],4)}
}else{
tube(0,0,20,16,[[0,.48],[7,.68,glow(1)],[18,.7,1],[34,1,0],[38,1,[22]],[52,1.1,0]])
tube(0,14,5,4,[[18,.4],[30,1,[23]],[52,1,1]],4)}
function panel(x,y,z,a,b,c){let pts=[[-a,-b],[a,-b],[a,b],[-a,b]].map(([u,v])=>[x+u,y+.18*v,z+v]);tri(pts[0],pts[1],pts[2],c);tri(pts[2],pts[3],pts[0],c)}
panel(0,23,75,10,17,2);panel(0,24,75,9,16,3)
for(let i=0;i<5;i++){
let z=63+i*6,ph=(t*5+5-i)%5
let f=m==0?.23+1.15*Math.exp(-ph*1.6):m==2?.4+.86*(t%2<.24):wave(i)
panel(0,26+(z-75)*.18,z,6,1.85,[10+i])}
for(let s of [-1,1]){
tube(s*13,18,4,4,[[56,.4],[63,1,2],[90,1,1],[93,.6,2]],4)
for(let j=0;j<4;j++)panel(s*14,22+j,66+j*6,3,1.4,3)
for(let z of [62,89])panel(s*8,26+(z-75)*.18,z,1,1,2)}

}}
let ids=new Uint16Array(W*H),map=new Map(),out=''
for(let m=0;m<4;m++){
ids.fill(0);map.clear();draw(m,0,0,0)
let spans=[],rows=[0]
for(let y=0;y<170;y++){
for(let x=0;x<210;){
let id=ids[y*420+x+210],i=x++
while(x<210&&ids[y*420+x+210]==id)x++
if(id)spans.push([i,x,id])
}rows.push(spans.length)}
if(map.size>150)throw Error(map.size)
console.log(m,map.size,spans.length)
out+='static const Face face'+m+'[]={{0,0,0,0},'+[...map.keys()].map(k=>'{'+k+'}')+'};\n'
out+='static const Span span'+m+'[]={'+spans.map(k=>'{'+k+'}')+'};\n'
out+='static const uint16_t index'+m+'[]={'+rows+'};\n'
}
require('fs').writeFileSync('panels.h',out)
