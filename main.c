#include "bsp_st7701.h"
#include "pio_rgb.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include <math.h>
#include "hardware/adc.h"
#include "hardware/structs/qmi.h"
#include "pico/multicore.h"
static uint16_t screen[480*480] __attribute__((aligned(4)));
static pio_rgb_info_t rgb={.width=480,.height=480,.transfer_size=38400,
 .framebuffer1=screen,
#ifdef FLIP565
 .pclk_freq=9375000,
#else
 .pclk_freq=12500000,
#endif
 .mode.enabled_transfer=false};
static bsp_display_info_t display={.width=480,.height=480,.brightness=85,.user_data=&rgb};
#ifdef FLIP565
static uint16_t *backPage=screen+240*480;
extern void lcd_swap(void);
static inline uint16_t pixel(unsigned c){return c;}
static void flip(void){
 lcd_swap();
 backPage=backPage==screen?screen+240*480:screen;
}
#define clearUI() memset(backPage,0,480*480)
#else
#define clearUI() memset(screen,0,sizeof(screen))
static inline void flip(void){}
#endif
static int addr;
static bool readreg(uint8_t r,uint8_t *b,int n){
 return i2c_write_timeout_us(i2c1,addr,&r,1,true,3000)==1 &&
 i2c_read_timeout_us(i2c1,addr,b,n,false,3000)==n;
}
static bool wr(uint8_t r,uint8_t v){
 uint8_t b[]={r,v};return i2c_write_timeout_us(i2c1,addr,b,2,false,3000)==2;
}
#include <stdio.h>
static void touchInit(void){
 gpio_init(16);gpio_set_dir(16,GPIO_OUT);gpio_put(16,0);
 gpio_init(17);gpio_pull_up(17);sleep_ms(20);gpio_put(16,1);sleep_ms(150);
 int prev=addr;addr=0x15;wr(0x15,1);sleep_ms(100);wr(0xfe,255);wr(0,0);addr=prev;
}
// Require a clean release before another tap.
static uint16_t *stripeUI;static int origin;
static void box(int x,int y,int w,int h,uint16_t c){
 int end=y+h;
 if(stripeUI){if(y<origin)y=origin;if(end>origin+20)end=origin+20;}
 for(int j=y;j<end;j++){
 if((unsigned)j>=480)continue;
 int left=x<0?0:x,right=x+w>480?480:x+w;
 for(int i=(left+1)/2;i<(right+1)/2;i++)backPage[j*240+i]=c;
 }
}
static void labelAt(int center,const char *s,int y,int z,int col){
 static const char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/";
 static const char *glyph[]={"75557","26227","71747","71717","55711","74717","74757","71111","75757","75717",
 "25755","65656","74447","65556","74647","74644","74557","55755","72227","11152","55655","44447","57755","57775","75557","75744","75573","75655","74717","72222","55557","55552","55775","55255","55222","71247","11244"};
 int len=0;while(s[len])len++;
 int x=center-(4*len-1)*z/2;
 for(;*s;s++,x+=4*z)for(int k=0;keys[k];k++)if(*s==keys[k])
 for(int j=0;j<5;j++)for(int i=0;i<3;i++)
 if((glyph[k][j]-'0')&(4>>i))box(x+i*z,y+j*z,z,z,col);
}
static void label(const char *s,int y,int z,int col){labelAt(240,s,y,z,col);}
static void busInit(bool recover){
 if(recover)i2c_deinit(i2c1);
 for(int i=6;i<=7;i++){gpio_init(i);gpio_pull_up(i);gpio_put(i,0);}
 sleep_us(20);
 if(recover){
 // Open drain: only drive low, release for high.
 for(int i=0;i<9&&!gpio_get(6);i++){
 gpio_set_dir(7,GPIO_OUT);sleep_us(10);
 gpio_set_dir(7,GPIO_IN);sleep_us(10);
 if(!gpio_get(7))break;
 }
 gpio_set_dir(7,GPIO_OUT);sleep_us(10);
 gpio_set_dir(6,GPIO_OUT);sleep_us(10);
 gpio_set_dir(7,GPIO_IN);sleep_us(10);
 gpio_set_dir(6,GPIO_IN);sleep_us(20);
 }
 i2c_init(i2c1,100000);
 for(int i=6;i<=7;i++)gpio_set_function(i,GPIO_FUNC_I2C);
}
#include <string.h>
#include <stdlib.h>
typedef struct {float x,y,z;} V;
static V add(V a,V b){return(V){a.x+b.x,a.y+b.y,a.z+b.z};}
static V mul(V a,float b){return(V){a.x*b,a.y*b,a.z*b};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return(V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V norm(V v){return mul(v,1.f/sqrtf(dot(v,v)+1e-16f));}
static V X,Y,Z,bias,gravity;
static void center(V a){
 X=(V){1,0,0};Y=(V){0,1,0};Z=(V){0,0,1};gravity=norm(a);
}
static V view(V a){return add(add(mul(X,a.x),mul(Y,a.y)),mul(Z,a.z));}
static bool sense(V *a,V *g){
 uint8_t b[12];if(!readreg(0x35,b,12))return false;
 int16_t v[6];memcpy(v,b,12);
 *a=mul((V){v[1],-v[0],v[2]},1.f/16384);
 *g=mul((V){v[4],-v[3],v[5]},0.017453293f/64);
 return true;
}
static bool initIMU(void){
 uint8_t id;
 for(addr=106;addr<=107;addr++)if(readreg(0,&id,1)&&id==5)break;
 if(addr>107||!wr(0x60,0xb0))return false;
 sleep_ms(150);
 if(!wr(2,0x40)||!wr(3,4)||!wr(4,0x54)||!wr(8,3))return false;
 sleep_ms(250);V sum={0},acc={0};
 for(int i=0;i<100;i++){
 V a,g;if(!sense(&a,&g)||dot(g,g)>.025f)return false;
 sum=add(sum,g);acc=add(acc,a);sleep_ms(10);}
 if(dot(acc,acc)<6400)return false;
 bias=mul(sum,.01f);center(acc);return true;
}
static void rotateView(V a,V g,float dt){
 V w=add(bias,mul(g,-1));
 if(fabsf(dot(a,a)-1)<.12f)w=add(w,mul(cross(view(gravity),norm(a)),1.6f));
 w=mul(w,dt);
 X=norm(add(X,cross(w,X)));Y=add(Y,cross(w,Y));Z=norm(cross(X,Y));Y=cross(Z,X);
}
#define ROWS 20
static int row;
#define frame ((uint16_t (*)[240])(backPage+240*row))
static uint8_t halfwidth[240];
static uint16_t pal[256];
static int rgb565(int r,int g,int b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
static void palette(void){
 
 for(int y=0;y<240;y++){
 int n=(int)sqrtf(14400-(y-120)*(y-120));
 halfwidth[y]=n;
 }
 pal[0]=pixel(0x0023);pal[1]=pixel(0x424e);pal[2]=pixel(0x84b7);pal[3]=pixel(0xb71f);pal[4]=pixel(0xffff);
 pal[5]=pixel(0xff49);pal[6]=pixel(0x24fd);pal[7]=pixel(0x12ec);pal[8]=pixel(0xfbe9);
 for(int i=0;i<64;i++){
 pal[16+i]=pixel(rgb565(8+i*2,9+i*3,40+i*3));
 pal[80+i]=pixel(rgb565(13+i*3,14+i*2,30+i));
 pal[144+i]=pixel(rgb565(28+i*3,12+i,42+i*3));
 pal[208+i%48]=pixel(rgb565(3+i,25+i*3,65+i*3));
 }}
static void px(int x,int y,int c){
 if((unsigned)y<240 && x>=120-halfwidth[y] && x<120+halfwidth[y]){
 int j=2*y-row;
 if((unsigned)j<ROWS){frame[j][x]=frame[j+1][x]=pal[c];}
 }
}
static void line(int x,int y,int u,int v,int c){
 if((y<row/2&&v<row/2)||(y>=(row+ROWS)/2&&v>=(row+ROWS)/2))return;
 if(y==v){
 int l=x<u?x:u,r=x>u?x:u;
 if(l<120-halfwidth[y])l=120-halfwidth[y];
 if(r>=120+halfwidth[y])r=119+halfwidth[y];
 if(l<=r)for(int j=0;j<2;j++)for(int x=l;x<=r;x++)frame[2*y-row+j][x]=pal[c];
 return;
 }
 int dx=abs(u-x),dy=-abs(v-y),sx=x<u?1:-1,sy=y<v?1:-1,e=dx+dy;
 while(1){px(x,y,c);if(x==u&&y==v)break;int d=2*e;
 if(d>=dy){e+=dy;x+=sx;}if(d<=dx){e+=dx;y+=sy;}}
}
static bool project(V p,int *x,int *y){
 if(p.z<.075f)return false;
 *x=120+(int)(146*p.x/p.z);*y=120+(int)(146*p.y/p.z);return true;
}
static void skyInit(void);
enum {GEO,METAL,TRAIL,PULSE,LIGHTS,PLANET,FPS,AUTOLOD,DUAL,ENGINE,ATMOS,NIGHT,MOON,CLOUDS,STARCOL,NEBULA,RINGS,METEOR,RELIEF,TWILIGHT,DEBRIS,EMBERS,CABIN,SWAY,SHAKE,STABLE,WORLD,SIZESEL,BOSS,WRECK,OPTIONS};
static uint8_t opt[OPTIONS]={1,1,2,1,1,2,1,1,1,1,0,0,1,1,0,0,1,0,0,0,0,0,1,1,0,1,0,0,1,2};
static int paint=-1;
static unsigned tick,fps;
static unsigned drawMS,waitMS,frameWait,frameStart;
static void meter(void){
 static unsigned prev,n;
 tick=time_us_32();
 if(!prev||tick-prev>1500000){prev=tick;n=0;}
 else if(++n&&tick-prev>=500000){fps=(n*1000000u+(tick-prev)/2)/(tick-prev);prev=tick;n=0;}
 frameStart=tick;frameWait=0;
}
#include "stats.h"
#include "system.h"
static int8_t stars[340][3];
static void skyInit(void){
 V group=direction();
 for(int i=0;i<340;i++){
 V p=direction();
 if(i%17==0)group=p;
 else if(i%17<4)p=norm(add(group,mul(p,.14f)));
 stars[i][0]=126*p.x;stars[i][1]=126*p.y;stars[i][2]=126*p.z;
 }}
static void sky(void){
 memset(frame,0,ROWS*480);
 if(!row){pal[80+63]=pixel(0xfdd0);pal[144+47]=pixel(0x9eff);}
 if(opt[NEBULA]){
 for(int i=0;i<3;i++){
 int cx,cy;if(!project(view(norm((V){stars[i*37][0],stars[i*37][1],stars[i*37][2]})),&cx,&cy))continue;
 if(i<3&&opt[NEBULA]){
 // Irregular wisps anchored in sky coordinates, no solid silhouette.
 if(abs(cy-row/2)<74)for(int j=0;j<14;j++){
 int u=cx+j*7-46,v=cy+j*3-20+(j*j*17%19)-9;
 int rad=7+(j*13%11);
 for(int y=row/2;y<(row+ROWS)/2;y++){
 int dy=y-v;if(abs(dy)>=rad)continue;
 for(int x=u-rad;x<=u+rad;x++){
 if((unsigned)x>=240)continue;
 int dx=x-u,h=rad*rad-dx*dx-dy*dy;
 if(h<=0)continue;
 unsigned noise=(unsigned)(x-cx)*314159u+(unsigned)(y-cy)*271829u;
 int f=(h*8/(rad*rad))+(int)((noise^(noise>>5))&3)-3;
 if(f>0){int k=y*2-row;uint16_t c=i==1?rgb565(3*f,f,5*f):rgb565(f,2*f,5*f);
 frame[k][x]=frame[k+1][x]=c;}
 }
 }
 }}
 }}
 unsigned ms=tick/1000%13000;
 if(opt[METEOR]&&ms<500){int x=36+ms/3,y=34+ms/6;line(x-17,y-9,x,y,2);px(x,y,4);}
 static int16_t points[340][3];static int visible;
 if(!row){
 visible=0;
 for(int i=0;i<340;i++){
 int8_t *s=stars[i];V p=view((V){s[0],s[1],s[2]});int x,y;
 if(p.z<80||!project(p,&x,&y))continue;
 points[visible][0]=x;points[visible][1]=y;points[visible++][2]=i;
 }}
 for(int k=0;k<visible;k++){
 int x=points[k][0],y=points[k][1],i=points[k][2];
 if(2*y<row-4||2*y>=row+ROWS+4)continue;
 if(i%43==0){line(x-2,y,x+2,y,2);line(x,y-2,x,y+2,2);}
 px(x,y,opt[STARCOL]&&i%5==0?(i%10?143:191):i%43?1+i%4:4);
 if(opt[STARCOL]&&i%13==0){px(x+1,y,2);px(x,y+1,1);}
 }}
extern unsigned scanline(void);
static void present(void){
 // Direct writes to the hidden page; no band copy.
 if(row==480-ROWS){
 unsigned dt=time_us_32()-frameStart;
 waitMS=(frameWait+500)/1000;drawMS=(dt-frameWait+500)/1000;
 }
}
#define STRIPES for(row=0;row<480;row+=ROWS)
static void title(const char *msg){
 clearUI();label("PORTAL",155,11,0x4fff);label(msg,270,5,0xffff);flip();
}
static void initColors(void){
 pal[0]=pixel(0x0001);pal[9]=pixel(0xe904);pal[10]=pixel(0x8004);pal[11]=pixel(0x0864);pal[12]=pixel(0x57f7);
 pal[13]=pixel(0xff56);pal[14]=pixel(0xb33e);pal[15]=pixel(0x0130);
 for(int i=0;i<64;i++){
 pal[16+i]=pixel(rgb565(3+i/4,12+2*i,48+3*i));
 pal[80+i]=pixel(rgb565(16+3*i,18+3*i,29+3*i));
 pal[144+i]=pixel(rgb565(55+3*i,24+2*i,15+i));
 }}
static void satellite(V pos,int r,int kind){
 V p=view(norm(pos));int x,y;if(p.z<.48f||!project(p,&x,&y))return;
 V axis=view(norm(cross(pos,(V){.34f,1,0})));
 float f=1/sqrtf(axis.x*axis.x+axis.y*axis.y+.00001f);
 int w=kind==1?r*3:r;if(2*(y+w)<row||2*(y-w)>=row+ROWS)return;
 for(int j=-w;j<=w;j++)if(2*(y+j)>=row&&2*(y+j)<row+ROWS)for(int i=-w;i<=w;i++){
 float a=f*(axis.x*i+axis.y*j),b=f*(axis.x*j-axis.y*i);
 float ring=(a*a+18*b*b)/(r*r);
 int d=r*r-i*i-j*j,c=0;
 if(d>=0){
 int k=24+(int)((sqrtf(d)*22-16*a-14*b)/r);
 if(kind==0&&((a+4)*(a+4)+(b+2)*(b+2)<8||(a-3)*(a-3)+(b-4)*(b-4)<4))k-=13;
 if(kind==1)k+=((int)(b+16)%4)*3;
 if(k<1)k=1;if(k>63)k=63;
 c=kind==2?(theme%2?80:144)+((k*3)>>2):kind==1?144+((k*3)>>2):80+k;
 }
 if(kind==1&&(d<0||b>0)&&ring>1.7f&&ring<6.4f)c=ring<3?13:ring<4?159:ring<5.4f?5:8;
 if(c)px(x+i,y+j,c);
 }}
static void backdrop(void){
 unsigned bt=sampling?time_us_32():0;
 sky();
 if(opt[PLANET]&&(opt[MOON]||world==BINARY))satellite(moons[0],world==BINARY?26:14,0);

 if(sampling){unsigned t=time_us_32();work[SKY]+=t-bt;bt=t;}
 ocean(row);
 if(sampling)work[PLAN]+=time_us_32()-bt;
 for(int i=0;i<60;i++){
 static float cs[60],sn[60];if(!row){cs[i]=cosf(i*.104719755f);sn[i]=sinf(i*.104719755f);}int r=i%5?116:111;
 line(120+r*cs[i],120+r*sn[i],120+118*cs[i],120+118*sn[i],i%5?7:6);}
}
static unsigned lives=5,difficulty=0;
static float damage;
#include "styles.h"
static void cockpit(float remaining){
 overlay(remaining);
 if(row<55||row+ROWS>425)for(int j=0;j<20;j++){
 int w=43-j/2;
 line(120-w,7+j,120+w,7+j,j==19?(damage>0?9:6):11);
 line(120-w,232-j,120+w,232-j,j==19?7:11);
 }
}
static V burst;
static float laser,sparks;
static unsigned score;
static bool sound=false;
static uint32_t toneStart;
static int pitch;
typedef struct {unsigned short hz,ms;} Note;
static const Note wow[]={{392,95},{494,95},{587,95},{784,135},{988,130},{1175,180},{988,130},{1568,580},{0,0}};
static const Note sad[]={{523,280},{466,270},{392,330},{311,350},{294,300},{196,950},{0,0}};
static const Note *song;
static uint32_t musicStart;
static void tune(const Note *n){song=sound?n:NULL;musicStart=time_us_32();pitch=0;}
static void beep(int hz){
 if(!sound)return;
 pitch=hz;toneStart=time_us_32();
}
static void audio(void){
 if(!sound)song=NULL;
 if(song){
 unsigned elapsed=(time_us_32()-musicStart)/1000;
 while(song->ms&&elapsed>=song->ms){elapsed-=song->ms;musicStart+=song->ms*1000;song++;}
 if(song->ms){
 unsigned period=clock_get_hz(clk_sys)/16/song->hz;
 pwm_set_wrap(0,period-1);pwm_set_chan_level(0,0,elapsed+14<song->ms?period/3:0);return;
 }
 song=NULL;
 }
 unsigned ms=(time_us_32()-toneStart)/1000;
 if(!sound||ms>=110||!pitch){pwm_set_chan_level(0,0,0);pitch=0;return;}
 unsigned period=clock_get_hz(clk_sys)/16/(pitch*(140-ms)/140);
 pwm_set_wrap(0,period-1);pwm_set_chan_level(0,0,period/3);
}
#include "patrol.h"
enum {NONE,TAPPED,HELD};
static int tx,ty,firstX;static bool tracking,playing;
static int gesture(bool down,uint32_t now){
 static bool pressed,consumed;static uint32_t since;
 if(down){
 if(!pressed){pressed=true;consumed=false;since=now;}
 if(!consumed&&now-since>=650000){consumed=true;return HELD;}
 }else if(pressed){pressed=false;if(!consumed)return now-since>=650000?HELD:TAPPED;}
 return NONE;
}
static int input(void){
 uint8_t b[6];int old=addr;addr=0x15;
 bool ok=readreg(1,b,6);addr=old;if(!ok){if(playing&&levelLog)report.touch++;return NONE;}
 bool down=(b[1]&15)!=0;
 if(down){tx=((b[2]&15)<<8)|b[3];ty=((b[4]&15)<<8)|b[5];}
 if(down&&!tracking)firstX=tx;tracking=down;
 return gesture(down,time_us_32());
}
#include "hangar.h"
#include "armory.h"
#include "service.h"
static bool ended;
static void menu(bool paused){
 const char *names[]={"EASY","NORMAL","HARD"};
 tick=time_us_32();STRIPES{backdrop();present();}
 label("PORTAL",77,10,0x016c);label("PORTAL",72,10,0x57ff);
 label(ended?"GAME OVER":"ORBIT PATROL",136,5,ended?0xfb28:0xff69);
 box(39,180,194,60,0x0211);box(247,180,194,60,paused?0x03b4:0x0864);
 labelAt(136,"NEW GAME",198,5,0xffff);
 labelAt(344,"CONTINUE",198,5,paused?0xffff:0x636e);
 box(62,255,170,54,0x08eb);labelAt(147,sound?"SOUND ON":"SOUND OFF",272,4,0xff69);
 box(248,255,170,54,0x0211);labelAt(333,names[difficulty],272,4,0x57ff);
 box(80,320,152,50,0x0311);labelAt(156,"GRAPHICS",335,4,0xffff);
 box(248,320,152,50,0x4211);labelAt(324,"ARMORY",335,4,0xff69);
 char buf[32];snprintf(buf,sizeof buf,"KILLS %04u",score%10000);
 box(144,380,192,32,0x0864);label(buf,386,4,0xffff);flip();
}
int main(void){
#if PORTAL_MHZ == 200
 // Keep flash SCK <= 66.7 MHz. Flush the divider write via uncached XIP.
 uint32_t timing=qmi_hw->m[0].timing;
 unsigned div=timing&QMI_M0_TIMING_CLKDIV_BITS;
 if(div&&div<3){
 qmi_hw->m[0].timing=(timing&~QMI_M0_TIMING_CLKDIV_BITS)|3u;
 __dsb();
 (void)*(volatile const uint32_t *)XIP_NOCACHE_NOALLOC_BASE;
 __dsb();__isb();
 }
 div=qmi_hw->m[0].timing&QMI_M0_TIMING_CLKDIV_BITS;
 if(div>=3||!div)set_sys_clock_khz(200000,false);
#endif
 rgb.pclk_freq=clock_get_hz(clk_sys)/16;
 adc_init();adc_set_temp_sensor_enabled(true);adc_select_input(ADC_TEMPERATURE_CHANNEL_NUM);
 bsp_display_interface_t *lcd;
 bsp_display_new_st7701(&lcd,&display);lcd->init();
 gpio_set_function(0,GPIO_FUNC_PWM);pwm_set_clkdiv(0,16);pwm_set_enabled(0,true);
 multicore_launch_core1(planetWorker);
 palette();initColors();systemInit();skyInit();busInit(false);touchInit();
 bool started=false;
 for(;;){
 title("HOLD STILL");
 if(initIMU())break;
 title("IMU RETRY");sleep_ms(700);busInit(true);touchInit();
 }
 for(;;){
 clearUI();menu(started);
 for(;;){
 audio();sleep_ms(9);
 if(input()!=TAPPED)continue;
 static unsigned taps,previous;
 if(ty>=60&&ty<=135&&tx>=110&&tx<=370){
 unsigned t=time_us_32();if(t-previous>750000)taps=0;previous=t;
 if(++taps==5){taps=0;service();menu(started);}continue;}
 taps=0;
 if(ty>=315&&ty<375&&tx>=75&&tx<405){if(tx<240)hangar();else armory();menu(started);continue;}
 if(ty>=250&&ty<315&&tx>=244&&tx<422){difficulty=(difficulty+1)%3;beep(1050);menu(started);continue;}
 if(ty>=250&&ty<315&&tx>=58&&tx<236){
 sound=!sound;beep(1330);menu(started);continue;}
 if(ty<175||ty>=245)continue;
 bool fresh=tx>=39&&tx<233;
 if(!fresh&&!(started&&tx>=247&&tx<441))continue;
 V a,g;if(sense(&a,&g))center(a);
 if(fresh){
 active=difficulty;ended=false;started=true;lives=5;damage=0;score=0;sparks=laser=0;
 warp=0;beginSector(true);if(opt[BOSS]>=2)arrive();}else {resumeDifficulty();resumeContent();if(dread.phase)lockView();}
 song=NULL;beep(1200);break;
 }
 clearUI();
 int errors=0;uint32_t last=time_us_32();
 while(1){
 if(levelLog)startLoop=time_us_32();
 audio();V a,g;
 if(!sense(&a,&g)){
 if(levelLog)report.imu++;
 if(++errors>8){if(levelLog)report.recovery++;
 pitch=0;audio();busInit(true);touchInit();title("HOLD STILL");
 while(!initIMU()){title("IMU RETRY");sleep_ms(600);busInit(true);}
 break;}
 continue;}
 errors=0;uint32_t now=time_us_32();float dt=fminf(.06f,(now-last)*1e-6f);last=now;
 rotateView(a,g,dt);
 drift+=fminf(1,dt*10)*(fmaxf(-13,fminf(13,(g.y-bias.y)*-9))-drift);
 playing=true;int event=input();playing=false;
 if(event==HELD){center(a);laser=0;beep(950);break;}
 play(dt,event==TAPPED);
 if(!lives){started=false;ended=true;center(a);tune(sad);
 for(int j=0;j<35;j++){audio();input();sleep_ms(10);}break;}
 }
 }}
