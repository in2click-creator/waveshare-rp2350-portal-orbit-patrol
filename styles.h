static unsigned selectedStyle,style,sight;
static const char *styles[]={"PULSE","PLASMA","ION","SOLAR"};
static const char *sights[]={"CROSS","RING","HALF","DOT","BRACKET"};
static const int tones[]={1940,990,2660,1480};
static void circleHUD(int x,int y,int r,int col){
 if(2*(y+r)<row||2*(y-r)>=row+ROWS)return;
 int a=r,b=0,e=1-r;
 while(a>=b){
 for(int s=-1;s<=1;s+=2)for(int t=-1;t<=1;t+=2){
 px(x+s*a,y+t*b,col);px(x+s*b,y+t*a,col);}
 b++;if(e<0)e+=2*b+1;else{a--;e+=2*(b-a)+1;}
 }}
#include "trim.h"
static void overlay(float remaining){
 static const uint16_t colors[][4]={
 {0xf905,0x8002,0xdf3e,0x52ee},{0x07ff,0x0255,0x951f,0x21a9},
 {0xcaff,0x4814,0x93d9,0x20e7},{0xfd20,0xaac0,0xfffc,0x9c6a}};
 for(int j=0;j<4;j++)pal[252+j]=pixel(colors[style][j]);
 bool flash=remaining>0;
 int phase=flash?(int)(remaining*1000):0;
 if(!row)paintTrim(flash&&opt[CABIN]?remaining*3.9f:0);
 drawTrim();
 if(style==3&&flash&&row>=180&&row<300){
 int radius=3+(115-phase)*21/115;
 circleHUD(120,120,radius,252);
 if(phase>45)circleHUD(120,120,radius-1,5);
 for(int j=0;j<8;j++){
 float a=j*2.4f;int r=radius+3+j%3;
 px(120+r*cosf(a),120+r*sinf(a),5);}
 }
 for(int s=-1;s<=1;s+=2){
 if(flash&&row>=200&&row<380){
 if(style==2){
 int prev=0;
 int mx=s*(kick/3)+shift/2;
 for(int i=6;i<=48;i+=6){
 int off=i==48?0:((phase/23+i*7+s+2)%9)-4;
 int x0=120+s*(i-6)+prev+mx*(i-6)/48,y0=114+i+kick*(i-6)/96;
 int x1=120+s*i+off+mx*i/48,y1=120+i+kick*i/96;
 line(x0,y0,x1,y1,252);
 line(x0+1,y0,x1+1,y1,4);
 if(i%12==0)line(x1,y1,x1+s*10,y1-1,252);
 prev=off;}
 }else if(style==1){
 for(int j=0;j<3;j++){
 int a=(phase*46/115+j*16)%48;
 for(int k=4;k>=0;k--)circleHUD(120+s*a+(s*(kick/3)+shift/2)*a/48,120+a+kick*a/96,k,k<2?4:k==4?253:252);
 }
 }else{
 int width=style==3?3+phase/40:2;
 for(int k=-width;k<=width;k++)
 line(120+s*(45+kick/3)+k+shift/2,165+kick/2,120+k,120,abs(k)==width?253:abs(k)<=(style==3?2:0)?4:252);
 }
 circleHUD(120+s*(45+kick/3)+shift/2,165+kick/2,3+phase/24,252);
 }
 }
 if(row>=200&&row<280){
 if(sight==1)circleHUD(120,120,10,12);
 if(sight==0||sight==2)for(int s=-1;s<=1;s+=2){
 line(120+s*5,120,120+s*12,120,12);
 if(sight==0||s>0)line(120,120+s*5,120,120+s*12,12);}
 if(sight==4)for(int s=-1;s<=1;s+=2)for(int t=-1;t<=1;t+=2){
 line(120+s*10,120+t*10,120+s*5,120+t*10,12);
 line(120+s*10,120+t*10,120+s*10,120+t*5,12);}
 if(sight==3)circleHUD(120,120,1,12);
 px(120,120,4);
 }
}
