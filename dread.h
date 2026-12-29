#include "deckdraw.h"
enum {PATROL,ARRIVAL,DUEL,FINALE};
typedef struct {V from;float age;} Orb;
typedef struct {int hp,x,y;float blink,sector,delay;bool seen,entered;int fired;V tip;Orb ball[3];} Node;
static struct {int phase;float age,angle;V anchor,base[3];Node node[18];unsigned alive;} dread;
static V eye,rt,dn,fw;
static int remainingPorts(void){
 int n=0;for(int i=0;i<18;i++)n+=dread.node[i].hp>0;return n;
}
static void lockView(void){dread.anchor=(V){X.z,Y.z,Z.z};}
static void arrive(void){
 dread.phase=ARRIVAL;dread.age=dread.angle=0;lockView();
 dread.base[0]=X;dread.base[1]=Y;dread.base[2]=Z;
 for(int i=0;i<18;i++)dread.node[i]=(Node){.hp=1+(difficulty==2)};
 count=0;memset(pulses,0,sizeof pulses);
}
static bool dreadStep(float dt,bool fire){
 if(!dread.phase)return false;
 if(!opt[BOSS])return true;
 dread.age+=dt;
 if(dread.phase==ARRIVAL&&dread.age>2){dread.phase=DUEL;dread.age=0;}
 if(dread.phase==FINALE)return dread.age>4;
 if(dread.phase!=DUEL)return false;
 dread.angle+=dt*.21816616f;
 int target=-1,best=145;
 for(int i=0;i<18;i++){
 Node *p=dread.node+i;p->blink-=dt;
 if(!p->hp||!p->seen)continue;
 int x=p->x-120,y=p->y-120,d=x*x+y*y;
 if(d<best){best=d;target=i;}
 }
 if(fire&&target>=0){
 Node *p=dread.node+target;p->hp--;p->blink=.32f;beep(p->hp?1280:495);
 if(!p->hp)memset(p->ball,0,sizeof p->ball);
 if(!remainingPorts()){dread.phase=FINALE;dread.age=0;score+=5;}
 }
 return false;
}
static V orbitProject(V p){
 V d=add(p,mul(eye,-1));float iz=1.f/fmaxf(12,dot(d,fw));
 return (V){240+292*dot(d,rt)*iz,240+292*dot(d,dn)*iz,fminf(255,15400*iz)};
}
static void putDeck(int i,V p){
 V b=orbitProject(p);dbuf.q[i]=(Pt){fixed(b.x),fixed(b.y),fixed(b.z)};
}
static V skyBasis(V v){
 V q={v.x,-v.y,-v.z};return (V){dot(q,rt),dot(q,dn),dot(q,fw)};
}
static void orbitPrepare(void){
 float a=dread.angle,s=sinf(a),c=cosf(a),f=1.2f-.4f*cosf(3*a-.21f);
 if(dread.phase==ARRIVAL)f+=2*(1-dread.age*.5f);
 eye=mul((V){205*s,92*sinf(2*a),158*c},f);
 V look=view(dread.anchor);
 fw=norm(add((V){37*s,0,0},mul(eye,-1)));
 rt=norm(cross(fw,(V){0,1,0}));dn=cross(fw,rt);
 fw=norm(add(fw,add(mul(rt,-.58f*look.x),mul(dn,-.58f*look.y))));
 rt=norm(cross(fw,(V){0,1,0}));dn=cross(fw,rt);
 X=skyBasis(dread.base[0]);Y=skyBasis(dread.base[1]);Z=skyBasis(dread.base[2]);
 V delta={eye.x,-eye.y,158*.809f-eye.z};
 V shift={dot(delta,dread.base[0]),dot(delta,dread.base[1]),dot(delta,dread.base[2])};
 primary=norm(add(primary,mul(shift,-1.f/1700)));
 moons[0]=norm(add(moons[0],mul(shift,-1.f/1280)));
 vAxis=norm(cross(primary,uAxis));uAxis=cross(vAxis,primary);
 for(int i=0;i<NV;i++){
 const int16_t *p=verts21[i];
 if(i>=HULLV&&((i-HULLV)%TV)>=25)continue;
 putDeck(i,(V){p[0]/128.f,p[1]/128.f,p[2]/128.f});
 }
 dread.alive=0;
 for(int i=0;i<18;i++){
 Node *p=dread.node+i;const int *m=mounts[i];
 V o={m[0],m[1],m[2]},n={m[3],m[4],m[5]},x={1,0,0};
 V dir=norm(add(eye,mul(o,-1)));p->sector=dot(dir,n);
 V b=orbitProject(o);p->x=b.x*.5f;p->y=b.y*.5f;p->seen=false;
 if(!p->hp)continue;
 dread.alive|=2u<<i;
 float t=dread.age;
 V scan=norm(add(n,add(mul(x,.7f*sinf(t*1.6f+i)),mul(cross(n,x),.32f*cosf(t+i)))));
 V d=p->sector>.21f?norm(add(dir,mul(scan,.3f))):scan;
 V v=cross((V){0,1,0},d);v=dot(v,v)<1e-10f?x:norm(v);
 V u=cross(d,v),base=add(o,mul(n,2));
 p->tip=add(base,mul(d,11));
 for(int k=0;k<2;k++){
 V start=add(base,mul(v,k?1.7f:-1.7f));
 int idx=HULLV+i*TV+25+k*12;
 for(int j=0;j<8;j++){
 V q=add(start,add(mul(d,j&1?11:1),add(mul(u,j&2?1.1f:-1.1f),mul(v,j&4?1:-1))));
 putDeck(idx+j,q);}
 for(int j=0;j<4;j++)dbuf.q[idx+8+j]=dbuf.q[idx+1+2*(j^(j>>1))];
 }}
 for(int g=0;g<NT/16;g++){
 int l=32767,h=-32767;
 for(int i=g*16;i<g*16+16;i++){
 if(i>=HULLA&&!dread.node[(i-HULLA)/TA].hp)continue;
 for(int k=0;k<3;k++){int y=dbuf.q[faces21[i][k]].y;l=lo(l,y);h=hi(h,y);}}
 dbuf.low[g]=l;dbuf.high[g]=h;}
}
static void salvos(float dt){
 if(dread.phase!=DUEL)return;
 for(int i=0;i<18;i++){
 Node *p=dread.node+i;if(!p->hp)continue;
 for(int j=0;j<3;j++){
 Orb *b=p->ball+j;
 if(b->age>0&&(b->age+=dt)>=1.55f){
 b->age=0;if(j==2&&difficulty){impactDir=dread.anchor;damage=.3f;if(lives)lives--;beep(365);}
 }}
 if(p->sector<.12f){p->entered=false;continue;}
 if(!p->entered){p->delay=0;p->fired=0;}
 p->delay-=dt;
 if(!p->seen||p->sector<.21f||p->fired==3||p->delay>0)continue;
 p->entered=true;p->delay=.56f;
 p->ball[p->fired++]=(Orb){p->tip,.001f};
 }}
static void dreadDraw(void){
 if(!dread.phase)return;
 drawDeck(dread.alive);
 for(int j=0;j<ROWS;j++)for(int x=0;x<240;x++){
 int id=dbuf.owner[j][x];if(id)dread.node[id-1].seen=true;}
  // Band-local depth also masks the running lights.
 for(int i=0;i<24;i++){
 const float *p=lamps[i];V v=orbitProject((V){p[0],p[1],p[2]});
 if(eye.z*p[2]>0&&v.y>=row-2&&v.y<row+ROWS+2)glowDot(v,2,(tick/180000+i)%6?0x2698:65535);}
 for(int i=0;i<18;i++){
 Node *p=dread.node+i;
 if(p->blink>0)flare(p->x,p->y,3*p->blink);
 for(int j=0;j<3;j++){
 Orb *b=p->ball+j;if(!b->age)continue;
 float u=b->age/1.55f,k=u*u;V q=orbitProject(b->from);
 float side=(i%2?1:-1)*(j?1:-1);
 int x=j==2?240+(q.x-240)*(1-k)+side*35*sinf(3.14159f*u):q.x+side*410*k;
 int y=j==2?240+(q.y-240)*(1-k)-38*sinf(3.14159f*u):q.y+(i%3-1)*185*k-50*sinf(3.14159f*u);
 int r=4+16*k*u;if(y+r<row||y-r>=row+ROWS)continue;
 for(int h=hi(row,y-r);h<=lo(row+ROWS-1,y+r);h++)
 for(int l=hi(0,x-r+1)&~1;l<=lo(479,x+r);l+=2){
 int d=(l-x)*(l-x)+(h-y)*(h-y);if(d<=r*r)
 frame[h-row][l/2]=d<r*r/6?65535:j==2?(d<r*r/2?0xfd20:0xf903):(d<r*r/2?0x77ff:0x04bf);}
 }}
 if(dread.phase==FINALE)for(int j=0;j<6;j++)flare(60+24*j,120+14*sinf(j*7),1.6f*fmodf(dread.age*2+j*.2f,1));
}
static void arc16(int x,int y,int r,int col){
 int a=x+r,b=y;
 for(int i=1;i<=28;i++){
 float t=i*.22439948f;int u=x+roundf(r*cosf(t)),v=y+roundf(r*sinf(t));
 line(a,b,u,v,col);a=u;b=v;}
}
