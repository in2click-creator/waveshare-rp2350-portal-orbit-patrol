#include "maps.h"
enum {TERRA,SATURN,LUNA,DUNE,MAGMA,FROST,HOLLOW,SPLIT,STORM,BINARY};
static int world=BINARY,worldSize;
static float uvScale,cone;
static bool air;
static void chooseWorld(void){
 int last=world;
 if(opt[WORLD])world=opt[WORLD];
 else do world=1+rnd()%9;while(world==last);
 worldSize=opt[SIZESEL]?opt[SIZESEL]:1+rnd()%3;
}
static void worldSetup(void){
 float radius=worldSize==1?65:worldSize==2?105:worldSize==3?149:210;
 if(world==SATURN)radius*=.70f;
 uvScale=240*292/radius;
 if(world==SATURN&&opt[RINGS])radius*=2.14f;
 cone=1/(1+radius*radius/85264);
 air=false;
 moons[0]=norm(add(primary,mul(uAxis,(radius+37)/146)));
 if(world==TERRA||world==BINARY)return;
 static const unsigned tint[][3]={
 {0},{0x604341,0xd39864,0xffedc3},{0x1b1b20,0x848692,0xeeeeed},
 {0x380d09,0xb55327,0xffdc89},{0x120e18,0x653233,0xffeb55},
 {0x12244c,0x53b5cf,0xffffff},{0x14203f,0x674480,0xacfaff},
 {0x150f21,0x773633,0xffcd48},{0x302353,0x996c8d,0xffdfbf}};
 for(int i=0;i<64;i++){
 int j=i/32,k=i%32;unsigned a=tint[world][j],b=tint[world][j+1],c=0;
 for(int s=0;s<24;s+=8)c|=(((((a>>s)&255)*(32-k)+((b>>s)&255)*k)>>5)<<s);
 pal[16+i]=rgb565(c>>16,(c>>8)&255,c&255);
 }
}
