#include "globe.h"
static unsigned seed=13579,sector=1,kills,model,theme;
static unsigned rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static float unit(void){return (rnd()&65535)/65536.f;}
static V direction(void){
 float z=2*unit()-1,a=unit()*6.2831853f,r=sqrtf(1-z*z);
 return (V){r*cosf(a),r*sinf(a),z};
}
static bool randomSky;
static V primary,uAxis,vAxis,moons[3];
#include "worlds.h"
static void systemInit(void){
 static const int tint[5][6]={{17,87,198,46,158,142},{122,57,20,211,137,68},{34,93,131,129,196,218},{67,33,118,147,93,188},{116,35,29,181,87,58}};
 const int *p=tint[theme];
 for(int i=0;i<64;i++){
 int k=i/21; if(k>2)k=2;
 float f=.48f+.5f*(i%21)/20;
 pal[16+i]=pixel(i>=42?rgb565(139+5*(i-42),158+4*(i-42),184+3*(i-42)):rgb565(p[k*3]*f,p[k*3+1]*f,p[k*3+2]*f));
 }
 pal[14]=pixel(0x9bff);
 primary=norm((V){-.57f,.66f,.78f});
 moons[0]=(V){-.58f,-.33f,1};moons[1]=(V){.49f,-.49f,1};moons[2]=(V){-.2f,.17f,-1};
 if(randomSky){
 primary=direction();
 for(int i=0;i<3;i++){
 V q;do q=direction();while(dot(primary,q)>.7f||(i&&dot(moons[0],q)>.8f)||(i==2&&dot(moons[1],q)>.8f));
 moons[i]=q;}
 }
 uAxis=norm(cross(primary,fabsf(primary.y)<.9f?(V){0,1,0}:(V){1,0,0}));
 vAxis=cross(primary,uAxis);worldSetup();
}
// UV tiles in SRAM; the texture stays in flash. Rebuild only on settings changes.
static uint8_t shadeMap[64][64];
static uint16_t land[8][64];
static unsigned groundPhase,cloudPhase;
static bool worldFX,frozen;
static int rotS,rotC,spin;
static void weather(void){
 static unsigned old=~0u;
 unsigned cfg=world*128+theme*16+opt[NIGHT]*8+opt[TWILIGHT]*4+opt[RELIEF]*2+opt[ATMOS];
 worldFX=world==BINARY;
 static unsigned prev;
 static uint64_t elapsed;
 if(!frozen)elapsed+=(unsigned)(tick-prev);
 prev=tick;
 float yaw=(elapsed%72000000)*8.72664626e-8f;
 rotS=roundf(1024*sinf(yaw));rotC=roundf(1024*cosf(yaw));spin=(elapsed/140625)&511;
 groundPhase=(elapsed/100000)&511;cloudPhase=(elapsed/62000)&511;
 if(!worldFX||old==cfg)return;
 old=cfg;
 for(int y=0;y<64;y++)for(int x=0;x<64;x++){
 float u=(x-31.5f)/30,v=(y-31.5f)/30;
 float z=sqrtf(fmaxf(0,1-u*u-v*v));
 float sun=.45f*z-.81f*u-.34f*v;
 int level=7;
 if(opt[NIGHT])level=opt[TWILIGHT]?(int)fmaxf(0,fminf(7,3.5f+sun*11)):(sun<0?0:7);
 if(opt[RELIEF])level=(int)(level*(.65f+.35f*z)+.5f);
 shadeMap[y][x]=level;
 }
 for(int j=0;j<8;j++)for(int i=0;i<64;i++){
 unsigned c=pal[16+i];float k=.15f+.85f*j/7;
 land[j][i]=((int)((c>>11)*k+.5f)<<11)|((int)(((c>>5)&63)*k+.5f)<<5)|(int)((c&31)*k+.5f);
 }
}
static inline uint16_t terrain(int x,int y){
 int u=x-256,v=y-256;
 if(world==SATURN&&opt[RINGS]&&(unsigned)y<512&&(unsigned)(u+512)<1024){
 int k=y*1024+u+512;
 unsigned c=opt[RINGS]==2?colors7[ring7[k]]:colors21[ring21[k]];
 if(c)return c;
 }
 if(abs(u)>240||abs(v)>240||u*u+v*v>57600)return 0;
 int pos=abs(v)*241+abs(u);
 if(world!=BINARY){
 int z=altitude[pos],a=(u*rotC+z*rotS+512)>>10;
 int xx=256+a,yy=y,rr=a*a+v*v;
 if(world==LUNA){
 int lon=angles[pos]&255,lat=latitudes[abs(v)]&255;
 xx=(spin+(u<0?-lon:lon))&511;yy=256+(v<0?-2*lat:2*lat);
 }
 if(world==HOLLOW&&rr<84*84){
 // Intersections with the front and back of the spherical shell.
 if(!rotS)return 0;
 float end=rotS>0?-sqrtf(7056-v*v):sqrtf(7056-v*v);
 float depth=(a-end)*1024.f/rotS;
 if(depth>=2*z)return 0;
 int w=((z-depth)*rotC-u*rotS)/1024.f;
 int level=15+((w>>2)&7)+(int)(end*rotC/5000)+abs(w)/12;
 return pal[16+(level<2?2:level>63?63:level)];
 }
 unsigned t=biomes[(world-1)*262144+yy*512+xx];
 if(world==HOLLOW)t=rr<9216?57:t==255?32:t;
 if(t==255)return 0;
 unsigned c=pal[16+t];
 if((world==MAGMA||world==SPLIT)&&t>43)return c;
 int light=(126*z-223*u)>>8;
 int f=40+(light>0?light*9/10:0);if(f>256)f=256;
 return (((c>>11)*f>>8)<<11)|(((((c>>5)&63)*f)>>8)<<5)|(((c&31)*f)>>8);
 }
 unsigned a=angles[abs(v)*241+abs(u)],b=latitudes[abs(v)];
 int lon=a&255,lat=b&255;
 unsigned t=earth[(127+(v<0?-lat:lat))*512+((groundPhase+(u<0?-lon:lon))&511)];
 unsigned light=shadeMap[y>>3][x>>3];
 uint16_t color=land[light][t];
 if(opt[CLOUDS]){
 lon=a>>8;lat=b>>8;
 unsigned w=vapour[(127+(v<0?-lat:lat))*512+((cloudPhase+(u<0?-lon:lon))&511)];
 if(w){
 unsigned fg=land[light][63],bg=color;
 return ((((fg&0xf81f)*w+(bg&0xf81f)*(8-w))>>3)&0xf81f)|
 ((((fg&2016)*w+(bg&2016)*(8-w))>>3)&2016);
 }}
 return color;
}
// Gnomonic coordinates: dividing by the ray's axial component removes
// camera-dependent ray length. Smooth the fixed map in palette space.
static unsigned oceanRows(int start,int first,int last){
 int stride=frozen||opt[PLANET]==1?2:1;
 V d=view(primary),u=view(uAxis),v=view(vAxis);
 unsigned visible=0;if(d.z<.31f)return 0;
 for(int y=start+first;y<start+last;y+=stride){
 int j=y-240;float h=d.y*j+d.z*292,zz=85264+j*j;
 float hu=u.y*j+u.z*292,hv=v.y*j+v.z*292;
 int width=(int)sqrtf(57600-j*j);
 // Clip scanline to the projected circular disk; interpolate UV in 16px spans.
 int left=-width,right=width;
 float A=cone-d.x*d.x,B=h*d.x,C=cone*zz-h*h;
 if(A>.0001f){
 float disc=B*B-A*C;if(disc<0)continue;
 float r=sqrtf(disc);
 left=fmaxf(left,ceilf((B-r)/A));right=fminf(right,1+floorf((B+r)/A));
 }else{
 while(left<right&&(h+d.x*left<0||A*left*left-2*B*left+C>0))left++;
 while(right>left&&(h+d.x*(right-1)<0||A*(right-1)*(right-1)-2*B*(right-1)+C>0))right--;
 }
 left=(left+1)&~1;
 if(left>=right||h+d.x*left<=0)continue;
 visible=1;float w=uvScale/(h+d.x*left),a=(hu+u.x*left)*w,b=(hv+v.x*left)*w;
 int step=!frozen&&opt[PLANET]==3?2:4;
 for(int i=left;i<right;i+=16){
 int end=i+16;w=uvScale/(h+d.x*end);
 float aa=(hu+u.x*end)*w,bb=(hv+v.x*end)*w;
 float da=(aa-a)*.0625f*step,db=(bb-b)*.0625f*step;
 // Test the limb only near the rim. The squared UV radius is
 // convex along a span; both endpoints inside implies all samples inside.
 float rim=air?55100.f:57300.f;
 if(a*a+b*b<=rim&&aa*aa+bb*bb<=rim){
 int x=(int)((a+256.5f)*65536),z=(int)((b+256.5f)*65536);
 int dx=(int)(da*65536),dz=(int)(db*65536);
 for(int k=i;k<end&&k<right;k+=step,x+=dx,z+=dz){
 uint16_t color=terrain(x>>16,z>>16);
 if(!color)continue;
 frame[y-start][120+k/2]=color;
 if(step==4&&k+2<right)frame[y-start][121+k/2]=color;
 }
 }else{
 for(int k=i;k<end&&k<right;k+=step,a+=da,b+=db){
 float rr=a*a+b*b;
 uint16_t color=rr>264196?0:terrain((int)(a+256.5f),(int)(b+256.5f));
 
 if(!color)continue;
 frame[y-start][120+k/2]=color;
 if(step==4&&k+2<right)frame[y-start][121+k/2]=color;
 }
 }
 a=aa;b=bb;
 }
 if(stride==2)memcpy(&frame[y-start+1][120+left/2],&frame[y-start][120+left/2],(right-left+1)&~1);
 }return visible;}

// Core 1 owns only the lower half of the current band. Camera and palette
// remain immutable until the reply. No SDK locks or shared scratch storage.
static void shipWorker(void);
static void planetWorker(void){
 for(;;){
 unsigned y=multicore_fifo_pop_blocking();
 __dmb();unsigned t=(y&512)?time_us_32():0;
 unsigned visible=0;
 if(y&1024)shipWorker();
 else visible=oceanRows(y&511,ROWS/2,ROWS);
 unsigned elapsed=(y&512)?time_us_32()-t:0;
 __dmb();multicore_fifo_push_blocking((elapsed<<1)|visible);
 }
}
static void ocean(int start){
 if(!start)weather();
 if(!opt[PLANET]||view(primary).z<.31f)return;
 if(!opt[DUAL]){seenDisk|=oceanRows(start,0,ROWS);return;}
 __dmb();multicore_fifo_push_blocking(start|(sampling?512:0));
 seenDisk|=oceanRows(start,0,ROWS/2);
 unsigned t=sampling?time_us_32():0;
 unsigned answer=multicore_fifo_pop_blocking();__dmb();
 seenDisk|=answer&1;
 if(sampling){work[C1]+=answer>>1;work[JOIN]+=time_us_32()-t;}
}
