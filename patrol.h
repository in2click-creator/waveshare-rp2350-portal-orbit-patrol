#define MAX_SHIPS 8
typedef struct {V axis,side,pos,back,up;float bank,flash;float dist,speed,wait,glow;int hp;bool attack,fired;} Ship;
static Ship fleet[MAX_SHIPS];
static int count;
static float warp,rayX=1,rayY;
static V impactDir;
#include "render.h"
typedef struct {V dir;float timer;} Pulse;
static Pulse pulses[MAX_SHIPS];
static unsigned active;
static void resumeDifficulty(void){
 if(active==difficulty)return;
 for(int i=0;i<count;i++){
 Ship *s=&fleet[i];
 int hits=(int)active+1-s->hp;
 s->hp=hi(1,(int)difficulty+1-hits);
 if(!difficulty){s->flash=0;pulses[i].timer=0;}
 if(!active&&s->dist<=.53f)s->fired=true;
 }
 active=difficulty;
}
static void spawn(int i,float delay){
 V a=direction(),b;
 do b=direction();while(fabsf(dot(a,b))>.9f);
 cache[i].mesh=NULL;
 fleet[i]=(Ship){.axis=a,.side=norm(cross(a,b)),.dist=3.45f,.wait=delay,
 .speed=.46f+.13f*unit()+.012f*(count-2),.hp=difficulty+1,.attack=i==0||(i==2&&sector>=3)||(i==4&&sector>=6)};
}
static void arrow(V p,int color){
 float h=sqrtf(p.x*p.x+p.y*p.y);
 if(p.z>0&&146*h<=118*p.z)return;
 if(h>.025f){rayX=p.x/h;rayY=p.y/h;}
 for(int j=0;j<=10;j++){
 float r=118-j,w=.62f*j;
 line(120+r*rayX-w*rayY,120+r*rayY+w*rayX,120+r*rayX+w*rayY,120+r*rayY-w*rayX,color);
 }}
#include "dread.h"
#include "wreck.h"
static unsigned oldMap,oldSize;
static void resumeContent(void){
 if(opt[WORLD]!=oldMap||opt[SIZESEL]!=oldSize){
 if(opt[WORLD]!=oldMap||opt[WORLD])chooseWorld();
 else worldSize=opt[SIZESEL]?opt[SIZESEL]:1+rnd()%3;
 oldMap=opt[WORLD];oldSize=opt[SIZESEL];}
 worldSetup();
}
static void beginSector(bool first){
 style=first?selectedStyle:(style+1)%4;
 sector=first?1:sector+1;kills=0;
 static unsigned deck[12]={0,1,2,3,4,5,6,7,8,9,10,11},slot;
 if(first){
 seed^=time_us_32();if(!seed)seed=13579;
 for(unsigned i=11;i;i--){unsigned j=rnd()%(i+1),tmp=deck[i];deck[i]=deck[j];deck[j]=tmp;}
 slot=0;
 if(deck[0]==model){unsigned tmp=deck[1];deck[1]=deck[0];deck[0]=tmp;}
 }else slot=(slot+1)%12;
 model=deck[slot];
 randomSky=true;theme=(theme+1+rnd()%4)%5;
 count=sector>=4?MAX_SHIPS:sector+4;
 memset(cache,0,sizeof cache);memset(&dread,0,sizeof dread);memset(wrecks,0,sizeof wrecks);
 oldMap=opt[WORLD];oldSize=opt[SIZESEL];chooseWorld();
 systemInit();if(first&&(world==BINARY||opt[WORLD])){primary=norm((V){-.24f,-.08f,1});uAxis=norm(cross(primary,(V){0,1,0}));vAxis=cross(primary,uAxis);worldSetup();}skyInit();metal();memset(pulses,0,sizeof pulses);recoilTime=laser=sparks=damage=0;
 for(int i=0;i<count;i++)spawn(i,.15f*i);
}
static void jump(float dt){
 float t=1-warp/1.65f;
 static float ca[122],sa[122];
 STRIPES{memset(frame,0,ROWS*480);
 for(int i=0;i<122;i++){
 float a=i*2.399963f,r=fmodf(i*19+235*t*t,117),h=r*(.94f-.56f*sinf(t*3.14159f));
 if(!row){ca[i]=cosf(a);sa[i]=sinf(a);}
 line(120+h*ca[i],120+h*sa[i],120+r*ca[i],120+r*sa[i],i%3?7:3);}
 present();}char msg[32];snprintf(msg,sizeof msg,"SECTOR %02u",sector);label(msg,210,6,0xffff);label(styles[style],258,4,0xff69);flip();
 warp-=dt;
}
static void play(float dt,bool fire){
 if(warp>0){jump(dt);return;}
 for(int i=0;i<4;i++)if(wrecks[i].mode)wrecks[i].age+=dt;
 if(dreadStep(dt,fire)){beginSector(false);warp=1.65f;tune(wow);jump(dt);return;}
 damage-=dt;laser-=dt;sparks-=dt;for(int i=0;i<count;i++){
 Pulse *q=pulses+i;
 if(q->timer>0&&(q->timer-=dt)<=0){
 impactDir=q->dir;damage=.30f;if(lives)lives--;beep(365);}
 }
 recoilTime=fire?.24f:fmaxf(0,recoilTime-dt);
 if(fire){laser=.115f;beep(tones[style]);}

 float best=1e6f,near=1e6f;int target=-1,closest=-1;
 int order[MAX_SHIPS],n=0;
 for(int i=0;i<count;i++){
 Ship *s=fleet+i;
 if((s->wait-=dt)>0)continue;
 s->dist-=dt*s->speed;s->glow-=dt;
 if(s->dist< -1.6f){spawn(i,.25f);continue;}
 // Position and exact tangent share a single curve parameter.
 float d=s->dist,w=sqrtf(1+d*d),bend=s->attack?.32f:.48f;
 s->pos=add(mul(s->axis,d),mul(s->side,(s->attack?.36f:1.04f)+bend*(w-1)));
 s->back=norm(add(s->axis,mul(s->side,bend*d/w)));
 s->up=cross(s->axis,s->side);
 s->bank=-bend*1.35f/(w*w*w);
 s->flash-=dt;
 V p=view(s->pos);float dd=dot(p,p);int x,y;
 if(dd<near){near=dd;closest=i;}
 if(!project(p,&x,&y))continue;
 int r=fminf(72,20/sqrtf(dd));
 if(abs(x-120)>120+r||abs(y-120)>120+r)continue;
 int k=n++;
 while(k&&dot(fleet[order[k-1]].pos,fleet[order[k-1]].pos)<dd){order[k]=order[k-1];k--;}
 order[k]=i;
 if(fire&&dd<best&&abs(x-120)<=r+4&&abs(y-120)<=r*2/3+4){target=i;best=dd;}
 }
 if(target>=0){
 Ship *s=&fleet[target];
 if(--s->hp){s->glow=.085f;beep(1120);}
 else{
 burst=s->pos;wreckStart(burst);sparks=.47f;score++;kills++;beep(690);
 if(score%5==0)lives++;
 spawn(target,.48f);
 if(kills==10&&opt[BOSS]){arrive();n=0;closest=-1;}else if(kills==10){beginSector(false);warp=1.65f;tune(wow);jump(dt);return;}
 }}
 for(int i=0;i<count;i++){
 Ship *s=fleet+i;if(!difficulty||s->wait>0||s->fired||!s->attack||s->dist>.53f)continue;
 s->fired=true;s->flash=.115f;pulses[i]=(Pulse){norm(s->pos),.10f};
 }
 meter();resetCache();beginReport();
 V saveX=X,saveY=Y,saveZ=Z;
 if(opt[SHAKE]&&damage>0){
 float jitter=.067f*damage;
 V offset={jitter*sinf(tick*.00015f),jitter*cosf(tick*.00021f),0};
 X=add(X,cross(offset,X));Y=add(Y,cross(offset,Y));Z=add(Z,cross(offset,Z));
 }
 V savedP=primary,savedU=uAxis,savedV=vAxis,savedMoon=moons[0];
 frozen=dread.phase!=PATROL;
 if(frozen)orbitPrepare();
 STRIPES{backdrop();unsigned st=sampling?time_us_32():0;
 for(int k=0;k<n;k++){
 Ship *s=fleet+order[k];if(s->wait>0)continue;
 V p=view(s->pos);int x,y;if(!project(p,&x,&y))continue;
 vessel(s,p);
 float charge=1-(s->dist-.53f)/(.5f*s->speed);
 if(s->flash>0||(difficulty&&s->attack&&!s->fired&&charge>0)){
 V nose=view(add(s->pos,mul(s->back,-.092f)));
 if(project(nose,&x,&y))flare(x,y,s->flash>0?1:charge*.44f);
 }
 }
 if(sampling){unsigned t=time_us_32();work[SHIPS]+=t-st;st=t;}
 int x,y;
 if((!opt[WRECK]||sparks>.33f)&&sparks>0&&project(view(burst),&x,&y)){
 float d=(.47f-sparks)*94;
 for(int k=0;k<36;k++){
 float a=k*2.4f,h=d*(.42f+.16f*(k%5));
 int u=x+h*cosf(a),v=y+h*sinf(a);
 if(opt[DEBRIS]&&k%3==0){
 int col=sparks>.32f?5:sparks>.17f?8:1;
 int dx=3*cosf(a+d*.22f),dy=3*sinf(a+d*.22f);
 line(u-dx,v-dy,u+dx,v+dy,col);line(u-dx,v-dy,u-dy,v+dx,col);
 continue;}
 line(u,v,u+4*cosf(a),v+4*sinf(a),sparks>.33f?4:k%2?8:5);}}
 wreckDraw();dreadDraw();cockpit(laser);
 if(damage>0)halo(view(impactDir));
 if(closest>=0&&fleet[closest].wait<=0){
 Ship *s=fleet+closest;
 arrow(view(norm(s->pos)),difficulty&&s->attack&&!s->fired&&s->dist<1.38f?9:5);}
 stripeUI=frame[0];origin=row;
 char hud[36];
 if(opt[FPS]&&row==60){snprintf(hud,sizeof hud,"%u FPS DRAW %u WAIT %u",fps,drawMS,waitMS);label(hud,65,3,0xffff);}
 if(row==20||row==40){snprintf(hud,sizeof hud,"LIFE %u",lives);label(hud,25,4,damage>0?0xf900:0x57ff);}
 if(row==420||row==440){snprintf(hud,sizeof hud,"LV%02u  %02u/10",sector,kills);
 if(dread.phase==ARRIVAL)snprintf(hud,sizeof hud,"WARP SIGNAL");
 else if(dread.phase==DUEL)snprintf(hud,sizeof hud,"BOSS  %d/18",remainingPorts());
 else if(dread.phase==FINALE)snprintf(hud,sizeof hud,"CORE BREACH");
 label(hud,436,sector<1000?3:2,0xff69);}
 stripeUI=NULL;if(sampling)work[FX]+=time_us_32()-st;present();}
#ifdef FLIP565
 unsigned swapStart=time_us_32();flip();frameWait+=time_us_32()-swapStart;
 waitMS=(frameWait+500)/1000;
#endif
 X=saveX;Y=saveY;Z=saveZ;
 primary=savedP;uAxis=savedU;vAxis=savedV;moons[0]=savedMoon;
 if(frozen)salvos(dt);
 frozen=false;
 if(levelLog){
 unsigned ships=0,tris=0,cfg=0;
 for(int i=0;i<OPTIONS;i++)cfg=cfg*16777619u^opt[i];
 for(int i=0;i<n;i++){
 int id=order[i];if(!cache[id].ready||cache[id].bot<0||cache[id].top>=480)continue;
 ships++;tris+=cache[id].mesh->nt;}
 if(dread.phase){ships=1;tris=HULLA+TA*remainingPorts();}
 finishReport(ships,tris,cfg);
 }
}
