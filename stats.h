// Times in microseconds. Only flight frames, no menus or warp.
typedef struct {uint64_t total;unsigned peak,count;} Metric;
enum {FRAME,DRAW,WAIT,SKY,PLAN,SHIPS,FX,COPY,C1,JOIN,C0,STIME,METRICS};
typedef struct {
 Metric m[METRICS],scene[4];
 uint32_t bins[128],worst[5],info[5],imu,touch,recovery,frames;
 uint64_t ranges[6];
 unsigned maxShips,maxTri,config,changed;
} Report;
static Report report;
static unsigned levelLog=1,work[METRICS],startLoop,seenDisk;
static bool sampling;
static inline void record(Metric *m,unsigned n){
 m->total+=n;m->count++;if(n>m->peak)m->peak=n;
}
static inline void beginReport(void){
 sampling=levelLog==2&&!(report.frames&15);
 seenDisk=0;
 if(sampling)memset(work,0,sizeof work);
}
static void finishReport(unsigned ships,unsigned tris,unsigned cfg){
 if(!levelLog)return;
 unsigned end=time_us_32(),dt=end-startLoop;
 unsigned scene=(seenDisk?2:0)+(ships!=0);
 if(!report.frames)report.config=cfg;
 if(cfg!=report.config)report.changed=1;
 report.frames++;
 record(&report.m[FRAME],dt);record(&report.m[WAIT],frameWait);
 record(&report.m[DRAW],end-frameStart-frameWait);
 record(&report.scene[scene],dt);
 report.bins[dt>=254000?127:dt/2000]++;
 report.ranges[dt>100000?0:dt>66666?1:dt>50000?2:dt>40000?3:dt>33333?4:5]+=dt;
 if(ships>report.maxShips)report.maxShips=ships;
 if(tris>report.maxTri)report.maxTri=tris;
 if(dt>report.worst[4]){
 int i=4;while(i&&report.worst[i-1]<dt){
 report.worst[i]=report.worst[i-1];report.info[i]=report.info[i-1];i--;}
 report.worst[i]=dt;report.info[i]=scene*100000+ships*10000+tris;
 }
 if(sampling){
 unsigned idle=frameWait+work[JOIN];
 work[C0]=idle<dt?dt-idle:0;work[STIME]=dt;
 for(int i=SKY;i<METRICS;i++)record(&report.m[i],work[i]);
 sampling=false;
 }
}
