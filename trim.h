typedef struct {int8_t x,y,z,m;} Face;
typedef struct {uint8_t l,r,id;} Span;
#include "panels.h"
static const Face *const faces[]={face0,face1,face2,face3};
static const Span *const spans[]={span0,span1,span2,span3};
static const uint16_t *const starts[]={index0,index1,index2,index3};
#define NF(n) (sizeof(face##n)/sizeof(Face))
static const int nf[]={NF(0),NF(1),NF(2),NF(3)};
static uint16_t shadeTable[2][151];
static float drift;
static int shift,kick;
static float recoilTime;
static unsigned anim;
static int sat8(float a){return a>255?255:a<0?0:(int)a;}
static void paintTrim(float power){
 static const uint8_t baseColor[][3]={{123,148,177},{54,79,104},{74,68,99},{212,211,182},{27,38,53},{151,169,193},{9,14,24}};
 static const uint8_t light[][3]={{255,40,52},{0,223,255},{183,77,255},{255,157,12}};
 anim=time_us_32()/1000;
 float k=fminf(1,recoilTime/.24f);kick=(int)(18*k*k+.5f);
 shift=(int)roundf(opt[SWAY]?drift:0);
 V sun=view((V){.49f,-.79f,-.37f});
 for(int j=0;j<2;j++){
 unsigned t=anim+290*j;
 V l=norm((V){sun.x*(2*j-1),.6f-.5f*sun.y,sun.z});
 V h=norm(add(l,(V){0,.67f,.74f}));
 for(int i=1;i<nf[style];i++){
 Face p=faces[style][i];int m=p.m;
 float f,bright=0,spill=power*1.6f;
 const uint8_t *accent=light[style],*color=accent;
 if(m<4){
 color=baseColor[m?m+3:style];
 V n={p.x*.01f,p.y*.01f,p.z*.01f};
 float spec=fmaxf(0,dot(n,h));
 spec*=spec;spec*=spec;spec*=spec;spec*=spec;
 bright=spec*(m==1?70:180);
 f=.36f+.85f*fmaxf(0,dot(n,l));
 }else{
 spill=0;f=.9f;
 if(m>=10){
 f=.73f+.56f*sinf(t*.0047124f-(m%10)*.82f);
 if(style==0)f=(t/195)%5==m-10?1.4f:.24f;
 if(style==2)f=t%2000<210?1.3f:.43f;
 bright=fmaxf(0,f-1)*180;
 }}
 #define CH(k) sat8(color[k]*f+bright+accent[k]*spill)
 shadeTable[j][i]=pixel(rgb565(CH(0),CH(1),CH(2)));
 #undef CH
 }
 }}
static void drawTrim(void){
 if(row+ROWS<=310)return;
 const uint16_t *idx=starts[style];
 for(int y=row<310?310:row;y<row+ROWS;y++){
 int src=y-kick;
 if(src<310)continue;
 uint16_t *dst=frame[y-row];int mid=240+shift;
 for(int k=idx[src-310];k<idx[src-309];k++){
 Span a=spans[style][k];
 uint16_t l=shadeTable[0][a.id],r=shadeTable[1][a.id];
 int off=kick*2/3;
 for(int x=a.l+((mid+off+a.l)&1);x<a.r;x+=2){
 dst[(mid-x-off)/2]=l;dst[(mid+x+off)/2]=r;}
 }}
 if(style==2)for(int j=0;j<2;j++){
 unsigned t=(anim+290*j)%2000;
 if(t<160||(t>1210&&t<1300)){
 int x=120+(2*j-1)*(47+kick/3)+shift/2;
 line(x-4,171+kick/2,x,166+kick/2+t%3,252);line(x,166+kick/2+t%3,x+4,164+kick/2,4);}
 }
}
