// Offline asset compiler: cc -O2 assets.c -lm -o /tmp/art && /tmp/art > art.h
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static double h(int x,int y){
 unsigned a=x*317219u+y*791701u;
 a=(a^(a>>16))*0x7feb352du;a=(a^(a>>15))*0x846ca68bu;
 return ((a^(a>>16))&65535)/65535.;
}
static double noise(double x,double y){
 int i=floor(x),j=floor(y);x-=i;y-=j;x*=x*(3-2*x);y*=y*(3-2*y);
 return (h(i,j)*(1-x)+h(i+1,j)*x)*(1-y)+(h(i,j+1)*(1-x)+h(i+1,j+1)*x)*y;
}
int main(void){
 puts("static const unsigned char surface[512][512]={");
 for(int j=0;j<512;j++){
 printf("{");
 for(int i=0;i<512;i++){
 double x=i/72.,y=j/72.,a=noise(x,y),b=noise(x+11,y+4);
 double land=.65*a+.25*noise(x*2,y*2)+.1*noise(x*5,y*5);
 land=.94*land+.04*noise(x*15,y*15)+.02*noise(x*28,y*28);
 double s=x+.75*b,t=2*y+1.6*a;
 double cloud=.54*noise(s,t)+.27*noise(s*2,t*2)+.13*noise(s*4,t*4)+.06*noise(s*8,t*8);
 cloud=.95*cloud+.05*noise(s*15,t*15);
 int c=cloud>.56?42+fmin(21,(cloud-.56)*105):land>.53?21+fmin(20,(land-.53)*60):land*38;
 printf("%d,",c);
 }puts("},");}puts("};");
}
