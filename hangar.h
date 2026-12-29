static void key(int x,int y,int w,const char *name,int z,bool on){
 box(x-w/2,y-21,w,42,on?0x0393:0x10e4);
 labelAt(x,name,y-5*z/2,z,on?0xffff:0x9d37);
}
static unsigned tab;
static const uint8_t defaults[3][OPTIONS]={
 {0,0,0,0,0,1},
 {1,1,2,1,1,2,1,1,1,1,0,0,1,1,0,0,1,0,0,0,0,0,1,1,0,1},
 {1,1,3,1,1,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}};
static int preset(int n,bool apply){
 for(int i=0;i<WORLD;i++)if(i!=FPS&&i!=DUAL){
 if(apply)opt[i]=defaults[n][i];else if(opt[i]!=defaults[n][i])return 0;}
 return 1;
}
static void settings(void){
 static const char *names[]={"MESH","HULL","TRAIL","PULSE","LIGHTS","PLANET","FPS","AUTO LOD","DUAL","JET LIGHT","ATMOS","NIGHT","MOON","CLOUDS","STAR COLOR","NEBULA","RINGS","METEORS","RELIEF","DUSK","DEBRIS","EMBERS","FLASH","INERTIA","SHAKE","STABILIZE","MAP","SIZE","BOSS","WRECK"};
 static const char *ex[]={"OFF","GLOW","FLAME","BOOST"},*planet[]={"OFF","LOW","MED","HIGH"},*mat[]={"MATTE","METAL","CHROME"};
 clearUI();
 label(tab==0?"SHIP 1/3":tab==1?"WORLD 2/3":"FX 3/3",49,5,0x57ff);
 for(int j=0;j<10;j++){
 int i=tab*10+j;if(i>=OPTIONS)break;
 static const char *maps[]={"AUTO","RINGS","DEAD","DUNE","LAVA","ICE","HOLE","SPLIT","STORM","TWIN"};
 static const char *sizes[]={"AUTO","S","M","L","XL"},*wrecks[]={"OFF","PARTS","MIX","FIRE","NOVA"};
 static const char *boss[]={"OFF","ON","TEST"};
 const char *v=i==RINGS&&opt[i]==2?"EDGE":i==BOSS?boss[opt[i]]:i==WORLD?maps[opt[i]]:i==SIZESEL?sizes[opt[i]]:i==WRECK?wrecks[opt[i]]:i==PLANET?planet[opt[i]]:i==TRAIL?ex[opt[i]]:i==METAL?mat[opt[i]]:opt[i]?"ON":"OFF";
 char b[24];snprintf(b,sizeof b,"%s %s",names[i],v);
 key(j%2?329:151,124+j/2*52,172,b,3,opt[i]||i==METAL);
 }
 
 key(134,391,74,"PREV",3,true);key(240,391,112,"BACK",4,true);key(346,391,74,"NEXT",3,true);flip();
}
static void hangar(void){
 static const char *names[]={"SWIFT","VIPER","DISC","DELTA","CROWN","HAMMER","NEEDLE","MANTA","TWIN","SCARAB","HALO","TRIDENT"};
 V oldX=X,oldY=Y,oldZ=Z;unsigned old=model;Ship saved=fleet[0];
 X=(V){1,0,0};Y=(V){0,1,0};Z=(V){0,0,1};
 float yaw=.78f,tilt=.32f;bool panel=false,dirty=true,drag=false,was=false;
 unsigned last=time_us_32(),change=last,moved=last-3000000,press=last;
 int lx=0,ly=0,sx=0,sy=0;
 paint=last%6;
 for(;;){
 audio();uint8_t b[6];int prev=addr;addr=0x15;
 bool ok=readreg(1,b,6);addr=prev;if(!ok)continue;
 bool down=(b[1]&15)!=0;
 unsigned now=time_us_32();float dt=fminf(.08f,(now-last)*.000001f);last=now;
 int delta=0;
 if(down){
 int x=((b[2]&15)<<8)|b[3],y=((b[4]&15)<<8)|b[5];
 if(!was){sx=lx=x;sy=ly=y;press=now;drag=false;}
 if(abs(x-sx)+abs(y-sy)>10)drag=true;
 if(drag&&!panel){yaw+=(x-lx)*.014f;tilt=fmaxf(-1.55f,fminf(1.55f,tilt+(y-ly)*.014f));moved=now;}
 lx=x;ly=y;change=now;
 }else if(was&&!drag){
 change=now;
 if(now-press>=650000)break;
 if(panel){
 if(sy>=366&&sy<416){if(sx<183)tab=(tab+2)%3;else if(sx>=297)tab=(tab+1)%3;else panel=false;}
 else if(sy>=98&&sy<358&&sx>=65&&sx<415){
 int j=10*tab+2*((sy-98)/52)+(sx>=240);
 if(j<OPTIONS)opt[j]=(opt[j]+1)%(j==WORLD?10:j==BOSS||j==RINGS?3:j==WRECK||j==SIZESEL?5:j==TRAIL||j==PLANET?4:j==METAL?3:2);}
 dirty=true;
 }else if(sy>=385){if(sx<240){tab=0;panel=true;dirty=true;}else break;}
 else if(sy>=320){preset(sx<180?0:sx<300?1:2,true);
 }else if(sx<100||sx>380)delta=sx<100?-1:1;
 else paint=(paint+1+now%5)%6;
 }
 was=down;
 if(panel){if(dirty)settings();dirty=false;sleep_ms(12);continue;}
 if(!down&&now-change>=8000000)delta=1;
 if(delta){model=(model+12+delta)%12;paint=(paint+1+now%5)%6;change=now;}
 if(!down&&now-moved>2200000)yaw+=dt*.69f;
 fleet[0]=(Ship){.back={sinf(yaw)*cosf(tilt),sinf(tilt),cosf(yaw)*cosf(tilt)},.up={0,1,0}};
 meter();resetCache();

 char buf[36];int nt=(opt[GEO]?detail:base)[model].nt;
 if(opt[FPS])snprintf(buf,sizeof buf,"%d TRI  %u FPS",nt,fps);
 else snprintf(buf,sizeof buf,"%d TRI",nt);
 STRIPES{sky();vessel(fleet,(V){0,0,.32f});
 stripeUI=frame[0];origin=row;
 if(row>=40&&row<100){
 label(names[model],47,5,0x57ff);
 label(buf,84,3,0xff69);}
 if(row>=200&&row<260){
 key(44,231,54,"L",5,true);key(436,231,54,"R",5,true);
 }if(row>=300){
 int selected=preset(0,false)?0:preset(1,false)?1:preset(2,false)?2:-1;
 if(selected<0)label("CUSTOM",310,3,0xff69);
 key(126,350,104,"BASIC",4,selected==0);
 key(240,350,112,"DETAIL",4,selected==1);
 key(354,350,104,"ULTRA",4,selected==2);
 key(176,404,120,"OPTIONS",4,true);key(304,404,120,"MENU",4,true);}
 stripeUI=NULL;present();}flip();
 }
 X=oldX;Y=oldY;Z=oldZ;model=old;fleet[0]=saved;paint=-1;
}
