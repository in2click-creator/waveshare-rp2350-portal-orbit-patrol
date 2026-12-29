typedef struct {const int16_t (*v)[3];const uint16_t (*t)[4];int nv,nt;} Mesh;
#include "fleet.h"
static const int scheme[]={0,3,2,1,5,4,0,1,2,5,3,4};
static uint8_t depth[ROWS][240];
static void metal(void){
 static const int base[][3]={{202,220,239},{103,126,164},{34,175,236},{32,219,251},{172,115,251},{89,233,255}};
 for(int j=0;j<6;j++)for(int i=0;i<8;i++){
 float f=.30f+.099f*i;
 pal[208+j*8+i]=pixel(rgb565(base[j][0]*f,base[j][1]*f,base[j][2]*f));
 }
 for(int i=0;i<16;i++)pal[192+i]=pixel(rgb565(15+16*i,4+5*i,6+i));
}
static int lo(int a,int b){return a<b?a:b;}
static int hi(int a,int b){return a>b?a:b;}
static uint16_t finish(int m,V n,uint8_t *history){
 static const unsigned paints[][3]={{0x535f70,0x293545,0x00dfff},{0x294a84,0x182842,0xff7900},{0x8c5836,0x393136,0x00ffce},{0x543764,0x242738,0xc44aff},{0x245953,0x202e36,0xffbb00},{0x88283c,0x302339,0x32dcff}};

 unsigned rgb=m==5?0x20ddff:m==2?0x064379:paints[paint>=0?paint:scheme[model]][m>=3?2:m];
 float light=fmaxf(0,dot(n,(V){-.48f,-.76f,-.43f}));
 float spec=fmaxf(0,dot(n,(V){-.29f,-.45f,-.845f}));
 spec*=spec;spec*=spec;spec*=spec;spec*=spec;
 float rim=1-fabsf(n.z),sky=fmaxf(0,-n.y),shine=sky*sky;
 shine*=shine;shine*=shine;
 float edge=.6f*rim*rim*rim+.44f*shine;
 float intensity=m==5?1:m>=3?.78f+.24f*light:m==2?.26f+.78f*sky:.25f+.84f*light;
 if(opt[METAL]==1){edge*=.42f;spec*=.32f;}
 if(!opt[METAL]){edge=0;spec=0;}
 float glint=spec*(m==2?215:135);
 if(m<2){
 // Preserve paint hue. Stabilize the light factor, not RGB channels.
 float gain=opt[METAL]==0?.65f+.35f*light:opt[METAL]==1?.46f+.64f*light:.32f+.79f*light;
 int step=(int)(gain*160+.5f);
 if(opt[STABLE]){
 int old=__atomic_load_n(history,__ATOMIC_RELAXED);
 if(old&&abs(step-old)<=3)step=old;
 __atomic_store_n(history,(uint8_t)step,__ATOMIC_RELAXED);
 }
 intensity=step/160.f;
 glint*=.72f;
 }
 if(m>=3){glint*=.12f;edge*=.1f;}
 if(m==5)glint+=35;
 return rgb565(lo(255,(rgb>>16)*intensity+glint+87*edge),lo(255,((rgb>>8)&255)*intensity+glint+142*edge),lo(255,(rgb&255)*intensity+glint+205*edge));
}
typedef struct {int16_t x,y,z;} Pt;
typedef struct {Pt q[330];int16_t ymin[38],ymax[38];int top,bot,tip[2];V start[3],end[3];bool ready;const Mesh *mesh;int paintKey;uint8_t history[608];} Cache;
#include "hulls.h"
typedef struct {Pt q[NV];int16_t low[NT/16],high[NT/16];uint8_t owner[ROWS][240];} DeckBuffer;
static union {Cache fleetCache[MAX_SHIPS];DeckBuffer deck;} workspace;
#define cache workspace.fleetCache
#define dbuf workspace.deck

static void resetCache(void){for(int i=0;i<MAX_SHIPS;i++)cache[i].ready=false;}
static V unpack(Pt a){return (V){a.x*.0625f,a.y*.0625f,a.z*.0625f};}
static V projectLocal(V p,V right,V down,V back,const int16_t *q,int tail){
 V d=mul(add(add(mul(right,q[0]),mul(down,q[1])),mul(back,q[2]+tail)),.000111f);
 float w=292.f/fmaxf(.045f,p.z+d.z);
 return (V){240+(p.x+d.x)*w,240+(p.y+d.y)*w,128-95*d.z/.111f};
}
static int fixed(float x){return (int)fmaxf(-32767,fminf(32767,16*x));}
static void glowDot(V v,int r,int col){
 int x=v.x,y=v.y;
 for(int j=hi(row,y-r);j<=lo(row+ROWS-1,y+r);j++)
 for(int i=hi(0,x-r);i<=lo(479,x+r);i++){
 int d=(i-x)*(i-x)+(j-y)*(j-y);
 if(d<=r*r&&depth[j-row][i>>1]<=v.z+3)frame[j-row][i>>1]=d<=r*r/6?65535:pixel(col);
 }
}
typedef struct {Ship *s;const Mesh *m;Cache *slot;float z;} ShipJob;
static ShipJob job;
static void drawMesh(Ship *s,const Mesh *m,Cache *slot,float z,int first,int last){
 const float scale=.111f;
 if(s)memset(depth[first],0,(last-first)*sizeof depth[0]);
 int y0=row+first,y1=row+last-1;
 for(int group=0;group<m->nt;group+=16){
 if(slot->ymin[group/16]>16*y1||slot->ymax[group/16]<16*y0)continue;
 for(int i=group;i<lo(group+16,m->nt);i++){
 const uint16_t *t=m->t[i];
 Pt A=slot->q[t[0]],B=slot->q[t[1]],C=slot->q[t[2]];
 int top=hi(y0,(lo(A.y,lo(B.y,C.y))+15)>>4);
 int bottom=lo(y1,hi(A.y,hi(B.y,C.y))>>4);
 if(top>bottom||hi(A.x,hi(B.x,C.x))<0||lo(A.x,lo(B.x,C.x))>479*16)continue;
 V a=unpack(A),b=unpack(B),c=unpack(C);
 V u=add(b,mul(a,-1)),v=add(c,mul(a,-1)),normal=cross(u,v);
 float det=normal.z;
 if(fabsf(det)<.01f)continue;
 float inv=1.f/det;
 float f=z*95/(292*scale);
 normal.x*=-1;normal.y*=-1;normal.z*=f;
 V face=mul(norm(normal),det>0?-1:1);
 uint16_t color=!s?pal[t[3]]:s->glow>0?65535:pixel(finish(t[3],face,slot->history+i));

 // Sort only after shading. Interpolate depth along a horizontal span.
 float dx=(u.z*v.y-v.z*u.y)*inv,dy=(v.z*u.x-u.z*v.x)*inv;
 float intercept=a.z-dx*a.x-dy*a.y;
 if(a.y>b.y){V q=a;a=b;b=q;}
 if(b.y>c.y){V q=c;c=b;b=q;}
 if(a.y>b.y){V q=a;a=b;b=q;}
 float ac=(c.x-a.x)/(c.y-a.y);
 float ab=b.y>a.y?(b.x-a.x)/(b.y-a.y):0;
 float bc=c.y>b.y?(c.x-b.x)/(c.y-b.y):0;
 for(int j=top;j<=bottom;j++){
 float x1=a.x+(j-a.y)*ac;
 float x2=(j<b.y||b.y==c.y)?a.x+(j-a.y)*ab:b.x+(j-b.y)*bc;
 int l=hi(0,(int)ceilf(fminf(x1,x2)-.0005f));
 int r=lo(479,(int)floorf(fmaxf(x1,x2)+.0005f));
 l=(l+1)&~1;
 float zz=intercept+dy*j+dx*l;
 for(int x=l;x<=r;x+=2,zz+=2*dx){
 int val=lo(255,hi(1,(int)zz));
 if(val>depth[j-row][x>>1]){depth[j-row][x>>1]=val;frame[j-row][x>>1]=color;}
 }
 }
 }
 }
}
static void shipWorker(void){drawMesh(job.s,job.m,job.slot,job.z,ROWS/2,ROWS);}
static void vessel(Ship *s,V p){
 if(p.z<=.145f)return;

 Cache *slot=cache+(s-fleet);
 bool high=opt[GEO]&&(!opt[AUTOLOD]||paint>=0||p.z<(slot->mesh==detail+model?1.06f:.90f));
 const Mesh *m=(high?detail:base)+model;
 if(!slot->ready){
 int key=(paint+1)*8+opt[METAL]*2+opt[STABLE];
 if(slot->mesh!=m||slot->paintKey!=key){memset(slot->history,0,sizeof slot->history);slot->paintKey=key;slot->mesh=m;}
 slot->ready=true;slot->top=480;slot->bot=-1;
 V z=s->back,x=norm(cross(s->up,z)),y=cross(z,x);
 V right=view(add(mul(x,cosf(s->bank)),mul(y,sinf(s->bank))));
 V back=view(z),down=cross(back,right);
 slot->tip[0]=slot->tip[1]=0;
 for(int i=0;i<m->nv;i++){
 V v=projectLocal(p,right,down,back,m->v[i],0);
 slot->q[i]=(Pt){fixed(v.x),fixed(v.y),fixed(v.z)};
 if(m->v[i][0]<m->v[slot->tip[0]][0])slot->tip[0]=i;
 if(m->v[i][0]>m->v[slot->tip[1]][0])slot->tip[1]=i;
 slot->top=lo(slot->top,v.y);slot->bot=hi(slot->bot,v.y);
 }
 // Cache vertical extent for each block of 16 faces.
 for(int i=0;i<m->nt;i+=16){
 int low=32767,high=-32767;
 for(int k=i;k<lo(i+16,m->nt);k++)for(int j=0;j<3;j++){
 int y=slot->q[m->t[k][j]].y;
 low=lo(low,y);high=hi(high,y);}
 slot->ymin[i/16]=low;slot->ymax[i/16]=high;
 }
 for(int i=0;i<3&&jets[model][i][3];i++){
 const int16_t *q=jets[model][i];
 slot->start[i]=projectLocal(p,right,down,back,q,10);
 static const int wave[]={55,88,65,112,74,49,94,69};
 unsigned t=tick/1000+83*i+53*(s-fleet),ph=t/195%8;
 int amp=opt[PULSE]?wave[ph]+(wave[(ph+1)%8]-wave[ph])*(int)(t%195)/195:80;
 int len=opt[TRAIL]<2&&!opt[EMBERS]?10:(opt[TRAIL]==3?13:7)*amp+q[3];
 slot->end[i]=projectLocal(p,right,down,back,q,len);
 if(opt[TRAIL]){
 slot->top=lo(slot->top,slot->end[i].y);slot->bot=hi(slot->bot,slot->end[i].y);}
 }
 }
 if(slot->top>=row+ROWS+18||slot->bot<row-18)return;
 bool dual=opt[DUAL]&&slot->bot-slot->top>58;
 if(dual){
 job=(ShipJob){s,m,slot,p.z};
 __dmb();multicore_fifo_push_blocking(1024|(sampling?512:0));
 }
 drawMesh(s,m,slot,p.z,0,dual?ROWS/2:ROWS);
 if(dual){
 unsigned t=sampling?time_us_32():0;
 unsigned answer=multicore_fifo_pop_blocking();__dmb();
 if(sampling){work[C1]+=answer>>1;work[JOIN]+=time_us_32()-t;}
 }
 for(int i=0;i<3&&jets[model][i][3];i++){
 V a=slot->start[i],b=slot->end[i];
 int radius=lo(15,hi(1, .028f*jets[model][i][3]/p.z));
 if(!opt[TRAIL]&&!opt[ENGINE]&&!opt[EMBERS])continue;
 static const uint16_t colors[2][4]={{0xfa20,0xff20,0xfc40,0xffac},{0x54ff,0x075f,0x92df,0x3dff}};
 int liver=paint>=0?paint:scheme[model];
 unsigned phase=opt[PULSE]?((tick/1000+83*i+53*(s-fleet))/195)%4:0;
 int col=colors[liver==4||liver==1][phase];
 if(opt[ENGINE]){
 int size=2*radius+2;
 for(int y=hi(row,(int)a.y-size);y<=lo(row+ROWS-1,(int)a.y+size);y++)
 for(int x=hi(0,(int)a.x-size);x<=lo(479,(int)a.x+size);x++){
 int dx=x-(int)a.x,dy=y-(int)a.y;
 if((x&1)||dx*dx+dy*dy>size*size||!depth[y-row][x>>1]||depth[y-row][x>>1]>a.z+5)continue;
 unsigned c=frame[y-row][x>>1];
 int red=c>>11,green=c>>5&63,blue=c&31;
 bool cold=liver==4||liver==1;
 frame[y-row][x>>1]=(lo(31,red+(cold?0:8))<<11)|(lo(63,green+6)<<5)|lo(31,blue+6*cold);
 }}
 if(opt[EMBERS])for(int j=0;j<7;j++){
 int age=((tick/1000)+j*41+i*17)%287;
 float f=age/287.f;
 int x=a.x+(b.x-a.x)*f+((j*7%11)-5)*f,y=a.y+(b.y-a.y)*f+((j*5%9)-4)*f;
 if((unsigned)x<480&&(unsigned)(y-row)<ROWS&&!depth[y-row][x>>1])
 frame[y-row][x>>1]=age<85?65535:age<180?pixel(col):pal[1];
 }
 if(!opt[TRAIL])continue;
 // Tapered cross sections, one pass along the dominant screen axis.
 float dx=b.x-a.x,dy=b.y-a.y;
 bool horizontal=fabsf(dx)>=fabsf(dy);
 float major=horizontal?dx:dy;
 int n=lo(1600,(int)fabsf(major));
 if(opt[TRAIL]>1&&n){
 float inv=1.f/n;
 for(int k=0;k<n;k++){
 float t=k*inv;
 int x=a.x+dx*t,y=a.y+dy*t,r=radius*(1-t);
 if(y+r<row||y-r>=row+ROWS)continue;
 int z=a.z+(b.z-a.z)*t;
 for(int j=-r;j<=r;j++){
 int xx=horizontal?x:x+j,yy=(horizontal?y+j:y)-row;
 if((unsigned)xx<480&&(unsigned)yy<ROWS&&depth[yy][xx>>1]<=z+2)
 frame[yy][xx>>1]=(abs(j)*3<=r&&t<.42f)?65535:pixel(col);
 }
 }}
 glowDot(a,radius,col);
 }
 if(opt[LIGHTS])for(int i=0;i<2;i++)if(((tick/125000+i*4)&7)<2)
 glowDot(unpack(slot->q[slot->tip[i]]),p.z<.7f?3:2,i?0x07ef:0xf804);
}
static void flare(int x,int y,float power){
 int r=2+power*10;
 if(2*(y+r)<row||2*(y-r)>=row+ROWS)return;
 for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
 int d=i*i+j*j;
 if(d<=r*r)px(x+i,y+j,d<r*r/6?4:d<r*r/2?8:207);
 }
 if(r>=8){line(x-r*2,y,x+r*2,y,8);line(x,y-r,x,y+r,4);}
}
static void halo(V p){
 float h=sqrtf(p.x*p.x+p.y*p.y);
 float f=p.z<=0?0:1/fmaxf(.22f,h);
 for(int y=row/2;y<(row+ROWS)/2;y++){
 int j=y-120;
 for(int i=-halfwidth[y];i<halfwidth[y];i++){
 int d=i*i+j*j;
 if(d<10609)continue;
 float side=p.z<=0?1:.58f+.42f*(i*p.x+j*p.y)*f/120;
 int k=(d-10609)*.0042f*side*damage/.30f;
 if(k>0)px(120+i,y,192+lo(k,15));
 }}
}
