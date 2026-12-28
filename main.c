#include "bsp_st7701.h"
#include "pio_rgb.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include <math.h>
static uint16_t screen[480*480] __attribute__((aligned(4)));
static pio_rgb_info_t rgb={.width=480,.height=480,.transfer_size=38400,
 .framebuffer1=screen,.pclk_freq=12500000,.mode.enabled_transfer=false};
static bsp_display_info_t display={.width=480,.height=480,.brightness=85,.user_data=&rgb};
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
static void box(int x,int y,int w,int h,uint16_t c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)screen[j*480+i]=c;
}
static void labelAt(int center,const char *s,int y,int z,int col){
 static const char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
 static const char *glyph[]={"75557","26227","71747","71717","55711","74717","74757","71111","75757","75717",
 "25755","65656","74447","65556","74647","74644","74557","55755","72227","11152","55655","44447","57755","57775","75557","75744","75573","75655","74717","72222","55557","55552","55775","55255","55222","71247"};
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
static unsigned char frame[45400];
static int offset[240],halfwidth[240];
static uint16_t pal[256];
static int rgb565(int r,int g,int b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
static void palette(void){
 int total=0;
 for(int y=0;y<240;y++){
 int n=(int)sqrtf(14400-(y-120)*(y-120));
 halfwidth[y]=n;offset[y]=total+n-120;total+=2*n;
 }
 pal[0]=0x0023;pal[1]=0x424e;pal[2]=0x84b7;pal[3]=0xb71f;pal[4]=0xffff;
 pal[5]=0xff49;pal[6]=0x24fd;pal[7]=0x12ec;pal[8]=0xfbe9;
 for(int i=0;i<64;i++){
 pal[16+i]=rgb565(8+i*2,9+i*3,40+i*3);
 pal[80+i]=rgb565(13+i*3,14+i*2,30+i);
 pal[144+i]=rgb565(28+i*3,12+i,42+i*3);
 pal[208+i%48]=rgb565(3+i,25+i*3,65+i*3);
 }}
static void px(int x,int y,int c){
 if((unsigned)y<240 && x>=120-halfwidth[y] && x<120+halfwidth[y])frame[offset[y]+x]=c;
}
static void line(int x,int y,int u,int v,int c){
 int dx=abs(u-x),dy=-abs(v-y),sx=x<u?1:-1,sy=y<v?1:-1,e=dx+dy;
 while(1){px(x,y,c);if(x==u&&y==v)break;int d=2*e;
 if(d>=dy){e+=dy;x+=sx;}if(d<=dx){e+=dx;y+=sy;}}
}
static bool project(V p,int *x,int *y){
 if(p.z<.075f)return false;
 *x=120+(int)(146*p.x/p.z);*y=120+(int)(146*p.y/p.z);return true;
}
// Fixed sky, generated once. Packed directions keep SRAM available for display DMA.
static int8_t stars[1152][3];
static void skyInit(void){
 for(int i=0;i<1152;i++){
 float z=(i+.5f)/576-1,r=sqrtf(1-z*z),t=i*2.399963f+(rand()%100)*.001f;
 stars[i][0]=126*r*cosf(t);stars[i][1]=126*r*sinf(t);stars[i][2]=126*z;
 }}
static void sky(void){
 memset(frame,0,sizeof frame);
 for(int i=0;i<1152;i++){
 int8_t *s=stars[i];V p=view((V){s[0],s[1],s[2]});int x,y;
 if(p.z<80||!project(p,&x,&y))continue;
 if(i%19==0){line(x-2,y,x+2,y,2);line(x,y-2,x,y+2,2);}
 px(x,y,i%19?1+i%4:4);
 }}
extern unsigned scanline(void);
static void present(void){
 uint32_t start=time_us_32();
 while((scanline()<395||scanline()>425)&&time_us_32()-start<30000)tight_loop_contents();
 for(int y=0;y<240;y++){
 uint32_t *p=(uint32_t*)(screen+y*960);
 for(int x=120-halfwidth[y];x<120+halfwidth[y];x++){
 uint32_t c=pal[frame[offset[y]+x]];p[x]=p[240+x]=c|(c<<16);
 }}
}
static void title(const char *msg){
 memset(screen,0,sizeof screen);label("PORTAL",155,11,0x4fff);label(msg,270,5,0xffff);
}
static void initColors(void){
 pal[0]=0x0001;pal[9]=0xe904;pal[10]=0x8004;pal[11]=0x0864;pal[12]=0x57f7;
 pal[13]=0xff56;pal[14]=0xb33e;pal[15]=0x0130;
 for(int i=0;i<64;i++){
 pal[16+i]=rgb565(3+i/4,12+2*i,48+3*i);
 pal[80+i]=rgb565(16+3*i,18+3*i,29+3*i);
 pal[144+i]=rgb565(55+3*i,24+2*i,15+i);
 }}
// Intersect the sky with a spherical cap. The limb stays visible even
// when the centre of the primary is behind the viewer.
static void ocean(void){
 V d=view(norm((V){-.57f,.66f,.78f}));
 if(d.z<.31f)return;
 for(int y=1;y<240;y++){
 int j=y-120;
 float h=d.y*j+d.z*146,zz=21316+j*j;
 for(int i=-halfwidth[y];i<halfwidth[y];i++){
 float l=h+d.x*i;
 if(l<=0)continue;
 float q=l*l-.794f*(zz+i*i);
 if(q<0)continue;
 int c=6;
 if(q>235){
 float a=i*X.x+j*X.y+146*X.z,b=i*Y.x+j*Y.y+146*Y.z;
 int u=(int)(a+300),v=(int)(b+300+.23f*a+.00012f*q);
 unsigned noise=((u/3)*13007u+(v/2)*7907u);noise^=noise>>5;
 int band=(v+(int)((noise>>4)&3)+((u>>3)&3))&31;
 int light=58-(int)(q*.008f);if(light<3)light=3;
 c=16+light;
 if(band<4||((band==13||band==14)&&((noise>>3)&3)))c=80+light;
 if(q<420)c=3;
 }
 frame[offset[y]+120+i]=c;
 }}}
static void satellite(V pos,int r,int kind){
 V p=view(norm(pos));int x,y;if(p.z<.48f||!project(p,&x,&y))return;
 V axis=view(norm(cross(pos,(V){.34f,1,0})));
 float f=1/sqrtf(axis.x*axis.x+axis.y*axis.y+.00001f);
 int w=kind==1?r*3:r;
 for(int j=-w;j<=w;j++)for(int i=-w;i<=w;i++){
 float a=f*(axis.x*i+axis.y*j),b=f*(axis.x*j-axis.y*i);
 float ring=(a*a+18*b*b)/(r*r);
 int d=r*r-i*i-j*j,c=0;
 if(d>=0){
 int k=24+(int)((sqrtf(d)*22-16*a-14*b)/r);
 if(kind==0&&((a+4)*(a+4)+(b+2)*(b+2)<8||(a-3)*(a-3)+(b-4)*(b-4)<4))k-=13;
 if(kind==1)k+=((int)(b+16)%4)*3;
 if(k<1)k=1;if(k>63)k=63;
 c=kind==2?144+k:kind==1?144+k:80+k;
 }
 if(kind==1&&(d<0||b>0)&&ring>1.7f&&ring<6.4f)c=ring<3?13:ring<4?159:ring<5.4f?5:8;
 if(c)px(x+i,y+j,c);
 }}
static void backdrop(void){
 sky();satellite((V){-.58f,-.33f,1},11,0);
 satellite((V){.49f,-.49f,1},8,1);satellite((V){-.2f,.17f,-1},5,2);
 ocean();
 for(int i=0;i<60;i++){
 float a=i*.104719755f;int r=i%5?116:111;
 line(120+r*cosf(a),120+r*sinf(a),120+118*cosf(a),120+118*sinf(a),i%5?7:6);}
}
static unsigned lives=3,difficulty=0;
static float damage;
static void ship(int x,int y,int r,int slope,int type,bool glow){
 for(int i=-r;i<=r;i++){
 int u=abs(i)*32/r,mid=y+i*slope/12;
 for(int j=-r*2/3;j<=r*2/3;j++){
 int v=j*32/r,w=abs(v),c=0;
 if(type==0){
 // Twin swept shields with tapered tips and offset running lights
 if(w<=2&&u<23)c=v<0?2:1;
 if(u>=16+w/4&&u<=32-w/3&&w<21){
 c=u<19+w/4?3:u>29-w/3?9:w<3?8:w>17?4:15;
 if(w>6&&w<10)c=7;
 }
 if(u*u+v*v<=123)c=(u*u+v*v>85)?2:v<-4?3:v<3?6:1;
 if(u*u+v*v<30)c=11; if(u*u+v*v<13)c=9; if(u<2&&w<2)c=5; if(u>=20&&u<=26&&w<2)c=10;
 }else{
 if(u>=5&&w>=u/2-3&&w<=u/2+3)c=w<u/2?9:10;
 if(u>=13&&u<=18&&w>=5&&w<=12)c=v<0?3:2;
 if(u>26&&w>=12&&w<=18)c=5;
 if(u<9&&w<13-u)c=u<4?(v<-4?6:4):9;
 if(u<3&&w<4)c=15;
 }
 if(c)px(x+i,mid+j,glow?4:c);
 }}
}
static void cockpit(int flash){
 for(int s=-1;s<=1;s+=2){
 // Both emitters and beams use the same diagonal through the sight.
 for(int i=56;i<=98;i++){
 int w=i<61?i-53:8+(i-61)/6;
 for(int k=-w;k<=w;k++){
 int c=abs(k)==w?2:k<-w+3?1:11;
 if(abs(k)<=1&&i<78)c=flash?4:6;
 if(k>3&&i>68&&i<83&&(i%6)<3)c=5;
 px(120+s*(i+k),120+i-k,c);
 px(120+s*(i+k),121+i-k,c);
 }}
 line(120+s*5,120,120+s*12,120,12);
 line(120,120+s*5,120,120+s*12,12);
 if(flash)for(int k=-3;k<=3;k++)line(120+s*56+k,176,120+k,120,k==0?4:abs(k)==1?9:10);
 }
 px(120,120,4);
 for(int j=0;j<20;j++){
 int w=43-j/2;
 line(120-w,7+j,120+w,7+j,j==19?(damage>0?9:6):11);
 line(120-w,232-j,120+w,232-j,j==19?7:11);
 }
}
typedef struct {V start,step;float age,life;int hp;float glow;} Ship;
static Ship fleet[6];
static V burst;
static float laser,sparks;
static unsigned score;
static bool sound=false;
static uint32_t toneStart;
static int pitch;
static void beep(int hz){
 if(!sound)return;
 pitch=hz;toneStart=time_us_32();
}
static void audio(void){
 unsigned ms=(time_us_32()-toneStart)/1000;
 if(!sound||ms>=110||!pitch){pwm_set_chan_level(0,0,0);pitch=0;return;}
 unsigned period=clock_get_hz(clk_sys)/16/(pitch*(140-ms)/140);
 pwm_set_wrap(0,period-1);pwm_set_chan_level(0,0,period/3);
}
static V world(V p){return (V){dot(X,p),dot(Y,p),dot(Z,p)};}
static void spawn(int i,bool first){
 float sign=i&1?1:-1;
 float a=first?i*.8f:(rand()%628)*.01f;
 V path={cosf(a),sinf(a),0};
 V start=mul(path,sign*1.35f),end=mul(path,-sign*1.35f);
 start.z=end.z=1.6f;
 float miss=(rand()%100-50)*.005f;
 start.y+=miss;end.y+=miss;
 if(i%3==0){
 start=mul(path,.48f);start.z=2.7f;start.y-=.25f;
 end=(V){0,0,.175f};
 }
 if(first&&i==1){start=(V){-.92f,.23f,1.6f};end=(V){1.2f,-.3f,1.6f};}
 fleet[i]=(Ship){world(start),world(add(end,mul(start,-1))),first&&i>=2?-i*1.3f:0,i%3==0?7.5f:5+i*.8f,(int)difficulty+1,0};
}
static void play(float dt,bool fire){
 damage-=dt;laser-=dt;sparks-=dt;
 if(fire){laser=.115f;beep(1940);}
 backdrop();
 int hit=-1;V impact={0};float best=10000;
 for(int i=0;i<6;i++){
 Ship *s=&fleet[i];s->age+=dt;s->glow-=dt;
 if(s->age<0)continue;
 if(s->age>s->life){
 if(i%3==0&&lives){lives--;damage=.45f;beep(345);}
 spawn(i,false);if(!lives)break;continue;}
 float phase=s->age/s->life;
 if(i%3==0)phase=phase*(2-phase);
 V pos=add(s->start,mul(s->step,phase)),p=view(pos);
 int x=0,y=0;bool visible=project(p,&x,&y);
 if(i%3==0&&s->life-s->age<2.2f){
 float len=sqrtf(p.x*p.x+p.y*p.y)+.001f;
 int u=120+105*p.x/len,v=120+105*p.y/len;
 if(!visible||(x-120)*(x-120)+(y-120)*(y-120)>10000){
 line(u-3,v,u+3,v,9);line(u,v-3,u,v+3,9);}
 }
 if(!visible)continue;
 int r=(int)(19/p.z);if(r>91)r=91;
 if(x<-r||y<-r||x>240+r||y>240+r)continue;
 int dx=x-120,dy=y-120;
 if(lives&&fire&&abs(dx)<=r+4&&abs(dy-dx*(i%3==0?0:i%2?3:-3)/12)<=r*2/3+4&&p.z<best){
 best=p.z;hit=i;impact=pos;}
 ship(x,y,r,i%3==0?0:i%2?3:-3,i%2,s->glow>0);
 }
 if(hit>=0&&lives){
 if(--fleet[hit].hp>0){fleet[hit].glow=.09f;beep(1120);}
 else {burst=impact;score++;if(score%5==0)lives++;sparks=.45f;spawn(hit,false);fleet[hit].age=-2;beep(690);}}
 int x,y;
 if(sparks>0&&project(view(burst),&x,&y)){
 float d=(.45f-sparks)*78;
 for(int k=0;k<23;k++){
 float a=k*2.4f,h=d*(.45f+.16f*(k%5));
 int u=x+h*cosf(a),v=y+h*sinf(a);
 line(u,v,u+3*cosf(a),v+3*sinf(a),sparks>.31f?4:k%2?8:5);}
 }
 cockpit(laser>0);present();
 char hud[28];
 snprintf(hud,sizeof hud,"LIFE %u",lives);
 label(hud,25,4,damage>0?0xf900:0x57ff);
 snprintf(hud,sizeof hud,"KILLS %04u",score%10000);
 label(hud,436,3,0xff69);
}
enum {NONE,TAPPED,HELD};
static int tx,ty;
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
 bool ok=readreg(1,b,6);addr=old;if(!ok)return NONE;
 bool down=(b[1]&15)!=0;
 if(down){tx=((b[2]&15)<<8)|b[3];ty=((b[4]&15)<<8)|b[5];}
 return gesture(down,time_us_32());
}
static bool ended;static unsigned active;
static void menu(bool paused){
 const char *names[]={"EASY","NORMAL","HARD"};
 backdrop();present();
 label("PORTAL",77,10,0x016c);label("PORTAL",72,10,0x57ff);
 label(ended?"GAME OVER":"ORBIT PATROL",136,5,ended?0xfb28:0xff69);
 box(39,180,194,60,0x0211);box(247,180,194,60,paused?0x03b4:0x0864);
 labelAt(136,"NEW GAME",198,5,0xffff);
 labelAt(344,"CONTINUE",198,5,paused?0xffff:0x636e);
 box(104,251,272,52,0x08eb);label(sound?"SOUND ON":"SOUND OFF",267,4,0xff69);
 box(124,314,232,51,0x0211);label(names[difficulty],327,5,0x57ff);
 char buf[32];snprintf(buf,sizeof buf,"KILLS %04u",score%10000);
 box(144,376,192,32,0x0864);label(buf,382,4,0xffff);
}
int main(void){
 bsp_display_interface_t *lcd;
 bsp_display_new_st7701(&lcd,&display);lcd->init();
 gpio_set_function(0,GPIO_FUNC_PWM);pwm_set_clkdiv(0,16);pwm_set_enabled(0,true);
 palette();initColors();skyInit();busInit(false);touchInit();
 bool started=false;
 for(;;){
 title("HOLD STILL");
 if(initIMU())break;
 title("IMU RETRY");sleep_ms(700);busInit(true);touchInit();
 }
 for(;;){
 memset(screen,0,sizeof screen);menu(started);
 for(;;){
 audio();sleep_ms(9);
 if(input()!=TAPPED)continue;
 if(ty>=309&&ty<370&&tx>=120&&tx<360){difficulty=(difficulty+1)%3;beep(1050);menu(started);continue;}
 if(ty>=246&&ty<308&&tx>=98&&tx<382){
 sound=!sound;beep(1330);menu(started);continue;}
 if(ty<175||ty>=245)continue;
 bool fresh=tx>=39&&tx<233;
 if(!fresh&&!(started&&tx>=247&&tx<441))continue;
 V a,g;if(sense(&a,&g))center(a);
 if(fresh){
 active=difficulty;ended=false;started=true;lives=3;damage=0;score=0;sparks=laser=0;
 for(int i=0;i<6;i++)spawn(i,true);}else difficulty=active;
 beep(1200);break;
 }
 memset(screen,0,sizeof screen);
 int errors=0;uint32_t last=time_us_32();
 while(1){
 audio();V a,g;
 if(!sense(&a,&g)){
 if(++errors>8){
 pitch=0;audio();busInit(true);touchInit();title("HOLD STILL");
 while(!initIMU()){title("IMU RETRY");sleep_ms(600);busInit(true);}
 break;}
 continue;}
 errors=0;uint32_t now=time_us_32();float dt=fminf(.06f,(now-last)*1e-6f);last=now;
 rotateView(a,g,dt);
 int event=input();
 if(event==HELD){center(a);laser=0;beep(950);break;}
 play(dt,event==TAPPED);
 if(!lives){started=false;ended=true;center(a);
 for(int j=0;j<35;j++){audio();input();sleep_ms(10);}break;}
 }
 }}
