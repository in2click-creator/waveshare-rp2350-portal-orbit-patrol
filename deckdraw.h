static void drawDeck(unsigned alive){
 memset(depth,0,sizeof depth);memset(dbuf.owner,0,sizeof dbuf.owner);
 int y0=row,y1=row+ROWS-1;
 for(int g=0;g<NT/16;g++){
 if(dbuf.low[g]>16*y1||dbuf.high[g]<16*y0)continue;
 for(int i=g*16;i<g*16+16;i++){
 int id=i<HULLA?0:1+(i-HULLA)/TA;
 if(id&&!(alive&(1u<<id)))continue;
 const uint16_t *t=faces21[i];
 Pt A=dbuf.q[t[0]],B=dbuf.q[t[1]],C=dbuf.q[t[2]];
 int top=hi(y0,(lo(A.y,lo(B.y,C.y))+15)>>4);
 int bottom=lo(y1,hi(A.y,hi(B.y,C.y))>>4);
 if(top>bottom||hi(A.x,hi(B.x,C.x))<0||lo(A.x,lo(B.x,C.x))>479*16)continue;
 V a=unpack(A),b=unpack(B),c=unpack(C);
 V u=add(b,mul(a,-1)),v=add(c,mul(a,-1)),normal=cross(u,v);
 float det=normal.z;
 if(fabsf(det)<.01f)continue;
 float inv=1.f/det;
 uint16_t color=t[3];
 // Sort only after shading. Interpolate depth along a horizontal span.
 float dx=(u.z*v.y-v.z*u.y)*inv,dy=(v.z*u.x-u.z*v.x)*inv;
 float intercept=a.z-dx*a.x-dy*a.y;
 if(a.y>b.y){V q=a;a=b;b=q;}
 if(b.y>c.y){V q=c;c=b;b=q;}
 if(a.y>b.y){V q=a;a=b;b=q;}
 float ac=(c.x-a.x)/(c.y-a.y);
 float ab=b.y>a.y?(b.x-a.x)/(b.y-a.y):0;
 float bc=c.y>b.y?(c.x-b.x)/(c.y-b.y):0;
 for(int j=top;j<=bottom;j++){
 float x1=a.x+(j-a.y)*ac;
 float x2=(j<b.y||b.y==c.y)?a.x+(j-a.y)*ab:b.x+(j-b.y)*bc;
 int l=hi(0,(int)ceilf(fminf(x1,x2)-.0005f));
 int r=lo(479,(int)floorf(fmaxf(x1,x2)+.0005f));
 l=(l+1)&~1;
 float zz=intercept+dy*j+dx*l;
 for(int x=l;x<=r;x+=2,zz+=2*dx){
 int val=lo(255,hi(1,(int)zz));
 if(val>depth[j-row][x>>1]){depth[j-row][x>>1]=val;frame[j-row][x>>1]=color;dbuf.owner[j-row][x>>1]=id;}
 }
 }
 }
 }
}
