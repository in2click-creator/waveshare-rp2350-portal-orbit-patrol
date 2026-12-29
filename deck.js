const {sin,cos,PI,round,max,min,sqrt}=Math,add=(a,b)=>a.map((x,i)=>x+b[i]),mul=(a,b)=>a.map(x=>x*b),sub=(a,b)=>add(a,mul(b,-1)),dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0),unit=a=>mul(a,1/Math.hypot(...a)),cross=([x,y,z],[u,v,w])=>[y*w-z*v,z*u-x*w,x*v-y*u],rgb=(c,f=1)=>[16,8,0].reduce((s,k,i)=>s|(min(255,((c>>k)&255)*f)>>(i==1?2:3))<<[11,5,0][i],0)
let V=[],A=[],nodes=[],lights=[],sun=unit([.43,.83,.47]),base=0x9caec1,dark=0x3e5164,trim=0xd57839,pale=0xd5e1e4,cyan=0x59fcff
function mesh(P,faces,col,active=-1){
 let j=V.length;V.push(...P)
 for(let face of faces){
 let [a,b,c,d]=face,n=unit(cross(sub(P[b],P[a]),sub(P[c],P[a]))),p=mul(add(P[a],P[c]),.5)
 if(dot(n,sub(p,mul(P.reduce(add),1/P.length)))<0)n=mul(n,-1)
 let f=col===cyan?1:.27+.76*max(0,dot(n,sun))+.15*max(0,-n[2])
 if(p[1]>10&&p[1]<14&&p[0]<-24&&p[0]>-53&&p[2]<3&&p[2]>-16)f*=.46
 let color=rgb(col,f)
 A.push([j+a,j+b,j+c,color,active]);if(d!=null)A.push([j+a,j+c,j+d,color,active])
 }}
function loft(sections,col){
 let P=[],faces=[]
 for(let [x,y,z,h,w] of sections){
 let i=P.length
 for(let [a,b] of [[1,.61],[.5,1],[-.5,1],[-1,.61],[-1,-.61],[-.5,-1],[.5,-1],[1,-.61]])P.push([x,y+a*h,z+b*w])
 if(i)for(let k=0;k<8;k++){let l=(k+1)%8;faces.push([i+k,i+l,i+l-8,i+k-8])}}
 for(let j of [0,P.length-8])for(let i=1;i<7;i++)faces.push([j,j+i,j+i+1])
 mesh(P,faces,col)}
function box(x,y,z,l,h,w,col){
 let p=[];for(let i=0;i<8;i++)p.push([x+(i&1?l:-l),y+(i&2?h:-h),z+(i&4?w:-w)])
 mesh(p,[[0,1,3,2],[4,5,7,6],[0,1,5,4],[2,3,7,6],[0,2,6,4],[1,3,7,5]],col)}
loft([[-84,0,0,12,23],[-63,0,0,15,26],[-27,0,0,13,22],[16,0,0,11,18],[64,0,0,8,12],[94,2,0,6,9]],base)
for(let s of [-1,1]){
 loft([[-85,0,21*s,7,8],[-59,0,23*s,10,9],[-33,0,20*s,6,6]],dark)
 loft([[-38,0,18*s,5,6],[33,0,16*s,6,5],[79,1,11*s,4,4],[97,1,9*s,3,2]],dark)
 for(let i=0;i<12;i++){
 let x=i*14-75,z=i<3?31:i<6?25-(i-3)*1.3:23-(i-6)*1.7
 box(x,0,s*(z-2),5.7,i<3?6:4,2.1,i==2||i==9?trim:i%2?base:0x70869c)
 box(x,0,s*(z+.2),5,.98,.4,dark)
 lights.push([x,0,s*(z+.8)])}
 for(let i=0;i<6;i++){
 let x=-62+i*24,h=15-i*1.25
 box(x,s*h,0,10,1.3,6,dark)
 box(x,s*(h+1.6),0,8,.6,4,i==4?trim:base)}
 for(let i=0;i<4;i++)nodes.push([[-68,-40,1,46][i],0,s*[32,26,23,19][i],0,0,s])
 for(let i=0;i<5;i++)nodes.push([[-61,-14,9,37,62][i],s*[16,14,13,11,10][i],0,0,s,0])
}
for(let [x,y,l,h,w,col] of [[-36,15,18,3,11,dark],[-35,20,13,2,9,base],[-39,25,6,4,5,dark],[-41,30,9,1,13,pale],[-41,32,8,1,12,cyan],[-41,34,8,1,12,base],[-43,39,1,5,1,dark],[-48,36,1,3,1,base]])box(x,y,0,l,h,w,col)
for(let s of [-1,1]){
 for(let i=0;i<11;i++){
 let x=-75+14*i,h=x<-63?14.5:15-(x+63)*.055,w=x<-63?24:26-(x+63)*.107
 let z=s*w*.53
 box(x,h,z,6,1.3,2.7,dark)
 box(x-.5,h+1.6,z,4.7,.7,2.1,i==2||i==8?trim:i%2?base:0x70869c)
 box(x,h+2.35,z,3,.18,.5,dark)
 box(x,-h,z,5.6,1.6,2.6,i%2?dark:base)
 }
 loft([[48,5,8*s,3,4],[76,6,7*s,3,3],[94,6,5*s,1,1]],0x586579)
}
for(let z of [-20,-10,0,10,20]){
 loft([[-91,0,z,5,4.7],[-84,0,z,6,5]],base)
 box(-91,0,z,.3,3.8,3.6,dark);box(-91.5,0,z,.3,2.9,2.8,cyan)}
let hullV=V.length,hullA=A.length;
const ends=[],tips=[];function turret(p,i,eye,t,pose=null){
 let o=p.slice(0,3),n=p.slice(3),x=[1,0,0],y=cross(n,x),P=[],faces=[]
 for(let k=0;k<3;k++)for(let j=0;j<8;j++){
 let a=j*PI/4,r=[5,4.6,2.7][k],l=k*8+j,h=k*8+(j+1)%8
 P.push(add(o,add(mul(n,[-1,2.2,4.2][k]),add(mul(x,r*cos(a)),mul(y,r*sin(a))))))
 if(k)faces.push([l,h,h-8,l-8])
 if(k==2)faces.push([l,h,24])}
 P.push(add(o,mul(n,5)));mesh(P,faces,0xe9a053,i)
 let dir=unit(sub(eye,o)),search=sin(t*1.6+i),b=unit(add(n,add(mul(x,search*.7),mul(y,.32*cos(t+i))))),d=dot(dir,n)>.21?unit(add(mul(b,.3),dir)):b
 if(pose)d=pose
 tips[i]=add(add(o,mul(n,2)),mul(d,11))
 let v=Math.hypot(d[0],d[2])<1e-6?x:unit(cross([0,1,0],d)),u=cross(d,v)
 ends[i]=[-1,1].map(s=>add(tips[i],mul(v,s*1.7)))
 for(let s of [-1,1]){
 let a=add(add(o,mul(n,2)),mul(v,s*1.7)),q=[]
 for(let j=0;j<8;j++)q.push(add(a,add(mul(d,j&1?11:1),add(mul(u,j&2?1.1:-1.1),mul(v,j&4?1:-1)))))
 mesh(q,[[0,1,3,2],[4,5,7,6],[0,1,5,4],[2,3,7,6]],pale,i)
 mesh([q[1],q[3],q[7],q[5]],[[0,1,2,3]],cyan,i)
 }}

nodes.forEach((p,i)=>turret(p,i,[0,0,180],0))
function array(type,name,rows){console.log('static const '+type+' '+name+'[][ '+rows[0].length+' ]={');for(const r of rows)console.log('{'+r.join(',')+'},');console.log('};')}
console.log('enum {HULLV='+hullV+',HULLA='+hullA+',NV='+V.length+',NT='+A.length+',TV='+(V.length-hullV)/18+',TA='+(A.length-hullA)/18+'};')
array('int16_t','verts21',V.map(p=>p.map(x=>round(x*128))))
array('uint16_t','faces21',A.map(p=>p.slice(0,4)))
array('int','mounts',nodes)
array('float','lamps',lights)
