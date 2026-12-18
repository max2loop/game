#pragma once
#include "render.h"
constexpr U glass=0x01356a80,wood=0x02815436,steel=0x043e515a,lamp=0x05ffdf92,white=0xeee7d2,curb=0xadaca2;
constexpr int RAIL=-39;
struct Target{V p;bool gone;};Target targets[6];
struct Car{V p;float yaw,speed;U paint;float hp,panic;bool parked,van;V momentum;float roll,spin;};
Car cars[48];int carN,driving=-1;
struct Person{
 V p;float yaw,panic,stride;int route;U color;
 bool down;float fall,fallYaw,fallStartYaw,fallVelocity;
 int hp=100,wound=0;float pain=0,burn=0,burnTick=0;
};
Person people[65];int peopleN;
struct Prop{V p;int type;float yaw;};Prop props[420];int propN;
void prop(V p,int type,float yaw=0){if(propN<420)props[propN++]={p,type,yaw};}
void put(int x,int y,int z,U col){if(inside(x,y,z))cells[id(x,y,z)]=col;}
void fill(int x,int y,int z,int w,int h,int d,U col){
 for(int a=y;a<y+h;a++)for(int b=z;b<z+d;b++)for(int c=x;c<x+w;c++)put(c,a,b,col);
}
int roadGap(int x){return iabs((x+440)%80-40);}
void tree(int x,int z){
 int ht=7+ri(6);
 U c[]={0x03839c48,0x039daf4b,0x03e7a336,0x0366a267,0x03d47030,0x034e925f};
 U col=c[ri(6)];
 fill(x,2,z,1,ht,1,0x02553c2d);
 for(int j=0;j<7;j++){
  int a=x+(j?ri(6)-3:0),b=z+(j?ri(6)-3:0),y=ht+ri(4);
  fill(a-2,y,b-2,4+ri(3),3+ri(3),4+ri(3),col);
 }
 fill(x-1,ht,z-1,4,8,4,col);
}
void streetlight(int x,int z,int dir){
 fill(x,2,z,1,12,1,steel);int a=dir==1?x:x-4;
 fill(a,14,z,5,1,1,steel);fill(dir==1?x+3:x-4,13,z,2,1,1,lamp);
}
void barrel(int x,int z){
 for(int j=0;j<3;j++)fill(x,j+2,z,2,1,2,j==1?0x07ffd567:0x07ba3725);
}
void signboard(int x,int y,int z,int dir,int type){
 // Letters on the street facades, each stroke is a destructible voxel.
 static const int rows[][5]={{7,5,5,5,5},{7,5,5,5,7},{7,5,7,4,4},{7,2,2,2,2},{7,4,6,4,7},{5,5,7,1,1},{5,5,6,5,5},{2,5,7,5,5},{7,4,4,4,7},{5,5,7,5,5},{5,5,7,1,1},{7,5,6,5,7},{2,5,5,5,5},{7,4,4,4,4},{7,2,2,2,7}};
 static const int names[][5]={{0,1,2,3,-1},{6,7,8,8,7},{8,4,11,4,2},{7,11,3,1,-1},{6,14,9,1,-1},{0,7,2,6,-1}};
 U colors[]={0x0474392c,0x04245950,0x0421465a,0x04993223,0x04303c54,0x043d623d};
 int count=names[type][4]<0?4:5;
 fill(x-2*count-1,y-1,z,4*count+1,7,1,colors[type]);
 for(int i=0;i<count;i++)for(int a=0;a<5;a++)for(int b=0;b<3;b++)
  if(rows[names[type][i]][a]&(1<<(2-b)))put(x+dir*(i*4-count*2+b),y+4-a,z,0xffd77e);
}
// Every tread has a vertical riser touching the tread below. Ground flights
// have a solid base. Higher flights have an open underside for headroom.
void stairs(int x,int y,int z,int steps,int width,U tread,U base){
 for(int i=0;i<steps;i++){
  int bottom=y==2?y:y+(i?i-1:0);
  fill(x+i,bottom,z,1,y+i-bottom,width,base);
  fill(x+i,y+i,z,1,1,width,tread);
 }
}
void house(int x,int z,int w,int d,int floors,int dir,int style,bool shops){
 U paint[]={0xc26543,0xe3bb75,0xcac1ab,0x629398,0xb95638,0x95ab9e,0xd78e55,0xd9d3ba,0x8597ab};
 U wall=paint[style%9],trim=style%3?0xeee6ce:0xe9bc89;
 fill(x,2,z,w,50,d,0);
 int h=2+floors*8,fx=x+w/2,fz=dir==1?z+d-1:z;
 for(int k=0;k<floors;k++){
  int y=2+8*k;
  U base=k==0&&shops?0x40525c:wall;
  for(int s=0;s<2;s++){
   int a=x+s*(w-1),b=z+s*(d-1);
   fill(x,y,b,w,8,1,base);fill(a,y,z,1,8,d,base);
   for(int j=2;j<w-3;j+=5){
    if(k==0&&iabs(x+j-fx)<=3)continue;
    int ww=shops&&!k?4:3;
    fill(x+j,y+2,b,ww,4,1,glass+ri(4)*0x040808);
    fill(x+j,y+1,b+(s?1:-1),ww,1,1,trim);
    if(k&&ri(5)==0)fill(x+j,y+5,b,3,1,1,0x0181a4a9);
   }
   for(int j=3;j<d-3;j+=6){
    fill(a,y+2,z+j,1,4,3,glass+ri(4)*0x040808);fill(a+(s?1:-1),y+1,z+j,1,1,3,trim);
   }
   fill(x,y+7,b,w,1,1,trim);fill(a,y+7,z,1,1,d,trim);
   if(k&&style%4==0&&s==1){
    fill(x+1,y,b+1,7,1,3,trim);fill(x+1,y+2,b+3,7,1,1,steel);
    fill(x+1,y+1,b+3,1,1,1,steel);fill(x+7,y+1,b+3,1,1,1,steel);
   }
  }
  fill(x+1,y+7,z+1,w-2,1,d-2,k==floors-1?0x646e72:0x02ac8059);
  // Keep the stairwell clear all the way up, including in the shorter station shops.
  int stair=z+3;
  fill(x+5,y+7,stair,7,1,3,0);
  stairs(x+4,y,stair,8,3,0x02b58050,0x02734b34);
  fill(x+12,y+7,stair,2,1,3,0x02996943);
  int ax=x+w-7,az=z+d/2;
  for(int a=0;a<4;a++)put(ax+3*(a/2),y,az+2*(a%2),wood);
  fill(ax,y+1,az,4,1,3,0x02c4935b);fill(ax+1,y+2,az,1,1,1,0xbee0dc);
  fill(x+w-4,y,z+2,3,2,4,0x026d4840);fill(x+w-2,y+2,z+2,1,2,4,wood);
  fill(fx-1,y+6,z+(d<14?d-3:d/2),3,1,1,lamp);
 }
 for(int s=0;s<2;s++){
  int a=z+s*(d-1);fill(fx-2,2,a,4,5,1,0);fill(fx-2,7,a,4,1,1,glass);
  fill(x-1,h,a+(s?1:-1),w+2,1,1,trim);fill(x+s*(w-1),h,z,1,1,d,trim);
  fill(x,h,a,w,1,1,trim);
 }
 fill(x+w-7,h,z+4,5,3,5,0x04909a9c);fill(x+w-6,h+3,z+5,3,1,3,steel);
 if(style%3==0){fill(x+6,h,z+5,1,8,1,steel);fill(x+4,h+6,z+5,5,1,1,steel);put(x+6,h+8,z+5,0x05ff3922);}
 if(shops){
  int from=dir>0?fz+1:fz-3;
  for(int a=1;a<w-1;a++)fill(x+a,8,from,1,1,3,(a/2)%2?white:(style%2?0xc64e30:0x207e7c));
  if(floors>1)signboard(fx,11,fz+dir,dir,style%6);
 }
}
void rail(){
 for(int i=0;i<2;i++){
  int z=RAIL+(i?3:-3);
  fill(-O,12,z,D,1,1,steel);fill(-O,10,z,D,2,1,0x04435861);
  for(int x=-O;x<O;x+=6){put(x,11,z,i?0xf9aa33:0xc2b39f);put(x+1,11,z,0x272d31);}
 }
 fill(-O,11,RAIL-2,D,1,5,0x045c6461);
 for(int x=-O;x<O;x+=3)fill(x,12,RAIL-2,1,1,5,0x02695749);
 for(int x=-160;x<=160;x+=80)for(int s=-1;s<2;s+=2){
  int a=x+s*17;
  fill(a-2,1,RAIL-2,4,9,5,0x06908f87);
  fill(a-3,8,RAIL-3,6,3,7,0x06abaa99);
  fill(a-5,10,RAIL-3,10,1,7,0x06c3bdaf);
 }
 for(int s=-1;s<=1;s+=2){
  int x=s==1?23:-61;
  fill(x,11,RAIL+4,39,2,4,0x698084);
  fill(x,12,RAIL+4,39,1,1,0xf5b535);
  fill(x,2,RAIL+8,20,16,4,0);
  stairs(x+3,2,RAIL+8,11,4,0xb7ae9c,0x06717774);
  fill(x+14,11,RAIL+8,6,2,4,0x8e907e);
  fill(x+18,2,RAIL+10,2,9,2,0x0478838b);
  for(int a=0;a<3;a++)fill(x+3+a*16,2,RAIL+6,2,11,2,0x0478838b);
 }
}
void streets(){
 for(int z=-O;z<O;z++)for(int x=-O;x<O;x++){
  int a=roadGap(x),b=roadGap(z);bool road=a<=10||b<=10;
  U c=0x474e54;
  if((a==0&&b>12)||(b==0&&a>12))c=0xdba649;
  if((a==9&&b>12)||(b==9&&a>12))c=0xe5dfcb;
  if((a<9&&(a%2==0)&&b>=10&&b<=12)||(b<9&&b%2==0&&a>=10&&a<=12))c=0xdedbc8;
  put(x,0,z,road?c:0x736350);
  if(!road)put(x,1,z,(a==11||b==11)?curb:((x+z)%6==0||x%6==0)?0x9c9b94:0xaba8a0);
 }
 for(int i=-160;i<=160;i+=80)for(int j=-160;j<=160;j+=80){
  for(int s=-1;s<=1;s+=2){
   streetlight(i+s*12,j+s*18,-s);
   int x=i+s*11,z=j-s*12;
   fill(x,2,z,1,9,1,steel);fill(x-1,8,z,3,5,1,0x04273338);prop(pos(x,9,z),1,s>0?PI:0);
   if(j<160){tree(i+s*14,j+(s==1?24:54));if(j!= -80)tree(i+s*14,j+39);}
   if(i<160){tree(i+(s==1?29:51),j+s*14);prop(pos(i+40,2,j+s*13),2,s==1?0:PI);}
   if(ri(3)==0)barrel(i+s*14,j+s*17);
  }
 }
}
void makeCity(){
 seed=897165;memset(cells,0,sizeof(cells));memset(dirty,1,sizeof(dirty));carN=peopleN=propN=0;driving=-1;
 streets();
 for(int i=-2;i<2;i++)for(int j=-2;j<2;j++){
  int x=i*80+17,z=j*80+17;
  for(int b=0;b<2;b++)for(int a=0;a<2;a++){
   int xx=x+a*25,zz=z+b*26;
   if(j==-1)zz=b?-24:-64;
   int h=2+ri(4),ty=ri(18);
   if((i==0&&j==0&&b==0&&a==0)||(i==-1&&j==-1&&!b&&a)){h=4;ty=6;}
   if(i==0&&j==-1&&a==0&&b){h=3;ty=3;}
   if(i==-1&&j==0&&a==1&&b==0){h=3;ty=4;}
   if(j==-1&&b)zz=-27;
   if((i==-1&&j==0&&a==0&&b==0)||(i==1&&j==0&&!a)||(i==-2&&j==-2&&a)){
    fill(xx,1,zz,22,1,20,0x738a44);
    for(int k=0;k<5;k++)tree(xx+2+ri(17),zz+2+ri(15));
    fill(xx+7,2,zz+8,7,1,6,0x579fae);fill(xx+10,3,zz+10,1,3,1,0xaabdc1);
    continue;
   }
   house(xx,zz,21+ri(2),j==-1?(b?11:17):20,h,b?1:-1,ty,(iabs(i+j+a+b)%3!=1)||(i==0&&j==-1&&b));
   if(a==1&&b==1)barrel(xx-3,zz+8);
  }
 }
 rail();
 for(int i=0;i<6;i++){
  int xs[]={17,-17,63,-63,97,-97},zs[]={21,-21,56,-61,-20,52};
  int x=xs[i],z=zs[i];
  int towards=(i==2||i==3)?(x<0?1:-1):(x<0?-1:1);
  for(int t=0;t<25&&!get(x,6,z);t++)x+=towards;
  if(!get(x,6,z)){x=17+i*2;z=17;}
  targets[i]={pos(x,6,z),false};
 }
 static U paints[]={0xd44726,0x2a909f,0xe2e1cd,0xe8a623,0x526576,0x293345,0xbc4b36,0x3c7db1};
 for(int a=0;a<2;a++)for(int t=-160;t<=160;t+=80)for(int k=0;k<4;k++){
  int s=k%2?1:-1;
  float yaw=a?s*PI/2:(s>0?0:PI),u=k*89-138+ri(29);
  V p=a?xyz(u,1,t+4*s):xyz(t+4*s,1,u);
  if((p-xyz(4,1,13)).len2()<144)p+=front(yaw)*31;
  cars[carN++]={p,yaw,10+rf()*8,paints[ri(8)],9,0,false,(k+t/80)%4==0};
 }
 cars[carN++]={{8,1,18},0,0,0xf5a323,10,0,true,false};
 cars[carN++]={{-8,1,-20},PI,0,0x4398ae,10,0,true,false};
 cars[carN++]={{28,1,8},PI/2,0,0xe9e5d0,12,0,true,true};
 cars[carN++]={{-8,1,26},PI,0,0xb83f29,10,0,true,false};
 for(int i=0;i<64;i++){
  int k=i%4,s=(i%2)?1:-1;float yaw=k*PI/2;
  int lane=((i/4)%3-1)*80+s*13;float a=rr(146);
  V p=k%2?xyz(a,2,lane):xyz(lane,2,a);
  if((p-xyz(4,1,13)).len2()<225)p.x+=38;
  people[peopleN++]={p,yaw,0,rf()*6,k,paints[ri(8)]};
 }
}
