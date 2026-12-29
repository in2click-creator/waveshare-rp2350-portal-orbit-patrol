s=open('main.c').read()
def part(a,b):return s[s.index(a):s.index(b,s.index(a))]
print("""#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
#define FLIP565 1
#define __dmb()
static unsigned time_us_32(void){static unsigned t;return t+=10;}
static void multicore_fifo_push_blocking(unsigned v){}
static unsigned multicore_fifo_pop_blocking(void){return 0;}
void lcd_swap(void){}
static uint16_t screen[480*480];
""")
print(part('static uint16_t *backPage','#else'),part('static uint16_t *stripeUI','static void busInit'),part('#include <string.h>','static bool sense'),part('#define ROWS','static void audio'), '#include "patrol.h"')
print("""
int main(){
 center((V){0,0,1});palette();initColors();opt[DUAL]=0;
 opt[NIGHT]=opt[ATMOS]=opt[RELIEF]=1;
 for(int k=1;k<=9;k++)for(int size=1;size<=4;size++){
 opt[WORLD]=k;opt[SIZESEL]=size;beginSector(true);
 primary=Z;uAxis=X;vAxis=Y;worldSetup();
 for(int j=1;j<=3;j++){opt[PLANET]=j;play(.016f,false);}
 }
 for(int enabled=0;enabled<=1;enabled++){
 beginSector(true);warp=0;opt[BOSS]=enabled;kills=9;count=1;
 fleet[0]=(Ship){.axis=Z,.dist=3,.hp=1,.side={0,0,0}};
 play(.03f,true);
 if(!enabled){assert(sector==2&&warp>0);continue;}
 assert(dread.phase==ARRIVAL&&count==0);
 for(int j=0;j<36;j++)play(.06f,false);
 assert(dread.phase==DUEL);
 difficulty=1;lives=100;
 play(.03f,false);
 int simultaneous=0;
 for(int i=0;i<18;i++)simultaneous+=dread.node[i].fired>0;
 printf("concurrent %d\\n",simultaneous);assert(simultaneous>=2);
 for(int j=0;j<90;j++)play(.035f,false);
 assert(lives<100);
 difficulty=0;arrive();dread.phase=DUEL;
 for(int j=0;j<360;j++){
 dread.angle=j*.017453293f;
 play(0,false);
 for(int i=0;i<18;i++){
 Node *p=dread.node+i;
 if(!p->seen||!p->hp)continue;
 int dx=p->x-120,dy=p->y-120;
 if(dx*dx+dy*dy>64*64)continue;
 dread.anchor=norm((V){-dx/84.f,-dy/84.f,1});
 play(0,false);
 dreadStep(0,true);
 lockView();break;
 }
 if(!remainingPorts())break;
 }
 printf("remaining %d\\n",remainingPorts());fflush(stdout);
 assert(dread.phase==FINALE);
 for(int j=0;j<68;j++)play(.06f,false);
 assert(sector==2&&warp>0);
 }
 warp=0;beginSector(true);arrive();opt[BOSS]=0;play(.03f,false);
 assert(sector==2&&warp>0);
 puts("OK");
}
""")
