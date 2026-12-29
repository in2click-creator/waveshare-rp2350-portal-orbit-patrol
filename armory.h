static void armory(void){
 unsigned shot=0;drift=0;
 for(;;){
 audio();int ev=input();
 if(ev==HELD){while(input()!=NONE)sleep_ms(5);break;}
 if(ev==TAPPED){
 if(ty>=380&&tx>=145&&tx<=335)break;
 if(ty>=55&&ty<160){
 if(ty<109)selectedStyle=style=(style+(tx<240?3:1))%4;
 else sight=(sight+(tx<240?4:1))%5;
 beep(1120);
 }else{shot=time_us_32();beep(tones[style]);}
 }
 unsigned age=time_us_32()-shot;
 recoilTime=shot&&age<240000?(240000-age)*.000001f:0;
 float fx=shot&&age<115000?(115000-age)*.000001f:0;
 STRIPES{
 sky();overlay(fx);origin=row;stripeUI=frame[0];
 if(row<60)label("ARMORY",29,5,0x57ff);
 if(row>=60&&row<160){
 for(int i=0;i<2;i++){
 int y=84+i*50;
 key(118,y,44,"L",4,true);key(362,y,44,"R",4,true);
 key(240,y,186,i?sights[sight]:styles[style],4,true);}
 }
 if(row>=360&&row<400)label("TAP TO TEST",365,3,0xff69);
 if(row>=380&&row<440)key(240,410,154,"BACK",4,true);
 stripeUI=NULL;present();
 }flip();
 }}
