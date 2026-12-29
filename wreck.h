static struct FragmentEvent {V pos;float age;int mode;} wrecks[4];
static void wreckStart(V p){
 static unsigned next;
 int mode=opt[WRECK];
 if(!mode)return;
 if(mode==2)mode=(int[]){1,3,4}[rnd()%3];
 wrecks[next++%4]=(struct FragmentEvent){p,0,mode};
}
static void wreckDraw(void){
 if(!opt[WRECK])return;
 for(int i=0;i<4;i++){
 struct FragmentEvent w=wrecks[i];float t=w.age;int x,y;
 if(!w.mode||t>=1.2f||!project(view(w.pos),&x,&y))continue;
 if(w.mode==4){
 arc16(x,y,5+t*58,t<.4f?4:t<.8f?6:7);
 if(t<.42f)flare(x,y,2-4*t);
 continue;}
 for(int j=0;j<7;j++){
 float a=j*2.4f,r=(w.mode==3?15:38)*t;
 int u=x+cosf(a)*r,v=y+sinf(a)*r+17*t*t;
 float b=a+t*(4+j);int dx=(7-5*t)*cosf(b),dy=(7-5*t)*sinf(b);
 line(u-dx,v-dy,u+dx,v+dy,t<.5f?214:218);
 line(u-dx,v-dy,u-dy/2,v+dx/2,219);
 line(u+dx,v+dy,u-dy/2,v+dx/2,217);
 if(w.mode==3&&j%2)flare(u,v,.6f-.45f*t);
 }
 if(w.mode==3&&t>.8f)flare(x,y+17,(1.2f-t)*4);
 }
}
