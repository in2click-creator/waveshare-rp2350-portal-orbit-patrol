extern char __end__,__HeapLimit,__flash_binary_end;
static unsigned ratio(uint64_t a,uint64_t b){return b?a/b:0;}
static void lineStat(int i,const char *name,unsigned a,unsigned b){
 char s[44];snprintf(s,sizeof s,"%-9s %7u %7u",name,a,b);
 label(s,96+i*30,3,i&1?0x97ff:0xffff);
}
static unsigned pct(unsigned n){
 uint64_t k=((uint64_t)report.frames*n+999)/1000;
 if(!k)return 0;
 for(unsigned i=0;i<127;i++){if(k<=report.bins[i])return 2*i+2;k-=report.bins[i];}
 return 255;
}
static void service(void){
 const char *names[]={"1 FRAME US AVG MAX","2 CORES FULL","3 STAGE US AVG MAX","4 SCENE N FPSX10","5 FPS TIME PCT","6 WORST US SNT","7 SYSTEM"};
 const char *modes[]={"OFF","LIGHT","FULL"};
 unsigned page=0;bool confirm=false;
 for(;;){
 clearUI();label(names[page],49,4,0x57ff);
 Metric *m=report.m;
 uint64_t all=m[FRAME].total,sample=m[STIME].total;
 if(page==0||page==2){
 const char *nn[]={"FRAME","DRAW","LCD WAIT","SKY","PLANET","SHIPS","FX HUD","COPY","CORE1","JOIN","CORE0"};
 int k=page?SKY:FRAME;
 for(int i=k;i<(page?STIME:SKY);i++)lineStat(i-k,nn[i],ratio(m[i].total,m[i].count),m[i].peak);
 if(!page){
 lineStat(3,"N FPSX10",report.frames,ratio(report.frames*10000000ULL,all));
 lineStat(4,"P99 MS",pct(990),pct(999));
 lineStat(5,"MAX N TRI",report.maxShips,report.maxTri);
 lineStat(6,"MIXED",report.changed,levelLog);}
 }else if(page==1){
 lineStat(0,"SAMPLES",m[STIME].count,report.frames);
 int ids[]={C0,C1,JOIN};const char *n[]={"C0 EST","C1 EST","JOIN"};
 for(int i=0;i<3;i++)lineStat(i+1,n[i],ratio(m[ids[i]].total*100,sample),m[ids[i]].peak);
 label("PCT AND PEAK US",258,3,0xff69);
 label("FULL EVERY 16 FRAMES",300,3,0x57ff);
 }else if(page==3){
 const char *n[]={"SPACE","SHIPS","DISK","BOTH"};
 for(int i=0;i<4;i++){Metric a=report.scene[i];lineStat(i,n[i],a.count,ratio(a.count*10000000ULL,a.total));}
 }else if(page==4){
 const char *n[]={"UNDER 10","10 TO 15","15 TO 20","20 TO 25","25 TO 30","30 PLUS"};
 for(int i=0;i<6;i++)lineStat(i,n[i],ratio(report.ranges[i]*100,all),ratio(report.ranges[i],1000));
 label("PCT AND TIME MS",300,3,0xff69);
 }else if(page==5){
 for(int i=0;i<5;i++)lineStat(i,"FRAME",report.worst[i],report.info[i]);
 label("SCENE / SHIPS / TRI",280,3,0xff69);
 }else{
 lineStat(0,"MHZ SEC",clock_get_hz(clk_sys)/1000000,time_us_64()/1000000);
 lineStat(1,"IMU TOUCH",report.imu,report.touch);
 unsigned raw=0;for(int i=0;i<32;i++)raw+=adc_read();
 int temp=(int)roundf(27-(raw*(3.3f/(4096*32))-.706f)/.001721f);
 lineStat(2,"REC TEMP C",report.recovery,temp<0?0:temp);
 lineStat(3,"HEAP CAP",(uintptr_t)&__HeapLimit-(uintptr_t)&__end__,0);
 lineStat(4,"LCD BYTES",sizeof screen,0);
 lineStat(5,"LOG BYTES",sizeof report,sizeof work);
 lineStat(6,"FLASH",(uintptr_t)&__flash_binary_end-0x10000000,0);
 }
 key(120,365,106,modes[levelLog],4,true);key(240,365,106,confirm?"SURE":"RESET",4,confirm);key(360,365,106,"BACK",4,true);
 label("L   SWIPE   R",411,3,0x57ff);
 flip();int e;do{audio();sleep_ms(10);e=input();}while(!e);
 if(e==HELD)return;
 int dx=tx-firstX;
 if(dx>36||dx< -36||ty<335)page=(page+((dx>36||(dx>=-36&&tx<240))?6:1))%7;
 else if(ty<=395){
 if(tx<180)levelLog=(levelLog+1)%3;
 else if(tx>=300)return;
 else if(confirm)memset(&report,0,sizeof report);
 else{confirm=true;continue;}
 }
 confirm=false;
 }
}
