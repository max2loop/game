#include "ui.h"
#include <cassert>
#include <ctime>
void fatal(const char*t){fprintf(stderr,"ERROR %s\n",t);exit(1);}
void capture(bool b){locked=b;}
void fullscreen(){full=!full;}
void advance(int ticks){
 for(int i=0;i<ticks;i++){
  update(1.f/120);memset(tap,0,256);
  if(i%2==0){short s[735];mixSound(s,735);}
  assert(!__builtin_isnan(pl.p.x)&&!__builtin_isnan(pl.p.y)&&!__builtin_isnan(pl.p.z));
 }
}
void fresh(){
 memset(held,0,sizeof(held));memset(tap,0,sizeof(tap));reset(false);soloKit.buy=0;mode=PLAY;
 carN=peopleN=0;pl.p={0,1,7};pl.yaw=pl.pitch=0;swapAnim=0;
}
void updateTests(){
 fresh();tap['5']=true;advance(2);assert(throwing.id==FRAG&&!grenades[0].life);
 tap[1]=true;advance(1);assert(grenades[0].life>0&&grenades[0].v.len()<12);
 advance(80);tap['6']=true;advance(2);tap[1]=held[1]=true;advance(150);
 assert(throwing.pulled&&!grenades[1].life);held[1]=false;advance(1);
 assert(grenades[0].type==FLASHBANG&&grenades[0].v.len()>30&&!throwing.id);puts("Quick and charged release passed");
 fresh();pl.p.x=12;peopleN=1;people[0]={{0,1,1},PI,0,0,2,white};
 grenades[0]={{0,1.18f,0},{},FIRE,-1,6,0,true};
 advance(5);assert(people[0].burn>0&&people[0].hp==91&&people[0].p.z>1);
 advance(410);assert(!people[0].burn&&!people[0].down&&people[0].p.z>6);
 fresh();peopleN=1;people[0]={{0,1,4},PI,0,0,2,white};
 explode({0,2,0},5.7f,-1,true);assert(people[0].hp<100&&!people[0].down);
 puts("Fire, flight, extinguishing and grenade falloff passed");
 fresh();float h=playerEye().y;held[17]=true;advance(32);
 assert(pl.crouch==1&&h-playerEye().y>1.5f&&heightNow()<2);
 fill(-3,3,-2,6,1,7,steel);held['W']=held[16]=true;advance(105);
 assert(pl.p.z<4&&pl.p.z>2&&sprint==0&&!body(pl.p));
 held[17]=false;advance(60);assert(pl.crouch==1&&!body(pl.p));
 held[16]=false;advance(145);assert(pl.crouch==0&&pl.p.z< -3&&!body(pl.p));
 held['C']=true;advance(25);assert(pl.crouch==1);
 puts("Crouch, tunnel, low ceiling and stand OK");
 for(int k=0;k<4;k++){
  fresh();carN=1;cars[0]={{0,1,0},k*.39f,0,amber,9,0,true,false};
  driving=0;pl.p={0,3,0};
  fill(-8,2,-9,16,6,18,0);fill(-8,2,-9,16,6,3,steel);fill(-8,2,6,16,6,3,steel);
  fill(-6,2,-5,3,6,10,steel);fill(3,2,-5,3,6,10,steel);
  tap['E']=true;advance(90);
  assert(driving<0&&clearFeet(pl.p)&&pl.ground&&!carAt(pl.p));
  printf("exit angle %d x %.3f y %.3f z %.3f\n",k,pl.p.x,pl.p.y,pl.p.z);
  assert(ab(pl.p.x)>5.99f||ab(pl.p.z)>8.99f);
 }
 fresh();carN=1;cars[0]={{0,1,0},0,0,amber,9,0,true,true};pl.p={0,1,0};
 advance(5);assert(clearFeet(pl.p));
 driving=0;explode(cars[0].p,5);advance(20);assert(driving<0&&carContact(pl.p)<0);
 fresh();carN=1;cars[0]={{0,1,0},0,0,amber,9,0,true,false};pl.p={3.5,1,0};
 for(int i=0;i<30;i++){
  tap['E']=true;advance(2);assert(driving==0);
  tap['E']=true;advance(5);assert(driving==-1&&clearFeet(pl.p));
 }
 reset(false);soloKit.buy=0;
 for(int i=0;i<carN;i++){
  V p={};assert(dismountSpot(i,p));assert(clearFeet(p));
 }
 puts("Blocked car exits, ejection, 30 re-entries and all 44 car spawns OK");
 fresh();
 for(int floor=0;floor<4;floor++){
  int y=2+8*floor;
  for(int j=0;j<8;j++){
   assert(get(21+j,y+j,21));
   if(j)assert(get(21+j,y+j-1,21));
  }
  pl.p={19.5f,float(y),21.5f};pl.yaw=PI/2;pl.v={};pl.ground=true;
  held['W']=true;advance(150);held['W']=false;
  printf("Floor %d, y %.2f\n",floor,pl.p.y);
  assert(pl.p.y==y+8&&!body(pl.p));
 }
 for(int j=0;j<11;j++)for(int y=2;y<=2+j;y++)assert(get(26+j,y,-30));
 pl.p={24.5f,2,-29.5f};pl.yaw=PI/2;pl.v={};pl.ground=true;held['W']=true;
 advance(189);held['W']=false;
 printf("Station height %.2f\n",pl.p.y);assert(pl.p.y==13);
 fresh();
 int climbs=0;
 for(int x=-160;x<160;x+=80)for(int z=-160;z<160;z+=80)
 for(int row=0;row<2;row++)for(int col=0;col<2;col++){
  int ax=x+17+25*col,az=z==-80?(row?-27:-64):z+17+26*row;
  for(int y=2;y<48;y+=8){
   if(get(ax+4,y,az+4)!=0x02b58050)continue;
   pl.p=xyz(ax+2.5f,y,az+4.5f);pl.yaw=PI/2;pl.v={};pl.ground=true;
   held['W']=true;advance(145);held['W']=false;
   if(pl.p.y!=y+8)printf("Failure at %d %d %d, y %.2f\n",ax,y,az,pl.p.y);
   assert(pl.p.y==y+8&&!body(pl.p));climbs++;
  }
 }
 assert(climbs>100);printf("Climbed %d individual flights\n",climbs);
 fresh();
 // Disconnect both the low and high ends of an upper flight.
 for(int x=24;x<=26;x+=2)for(int z=20;z<=22;z++)
  for(int y=10;y<=16;y++)removeBlock(x,y,z);
 advance(20);assert(!get(25,14,21));
 puts("Stair risers, four floors, station and detached section OK");
 for(int w=0;w<3;w++){
  fresh();weapon=w;peopleN=2;
  people[0]={{0,1,-6},PI,0,0,2,0xde8f23};people[1]={{0,1,-26},PI,0,0,2,0xcc4455};
  people[0].hp=20;
  pl.pitch=atan2(3.05f-playerEye().y,13.f);
  tap[1]=true;advance(104);
  assert(people[0].down&&people[0].fall==1&&!people[1].down);
  V base=people[0].p;
  advance(120);auto& doll=fallen[0];
  assert(doll.started&&doll.p[2].y<base.y+1.5f&&doll.p[2].y>base.y+.2f);
  assert(ab((doll.p[1]-doll.p[0]).len()-1.08f)<.16f);
  assert(ray({0,3.05,7},{0,0,-1},23).person<0);
  alert(pl.p,100);advance(400);assert((base-people[0].p).len()<.01f);
 }
 fresh();peopleN=1;people[0]={{0,1,-5},PI,0,0,2,white};weapon=0;
 V p={0,3,7},d={0,0,-1};
 assert(ray(p,d,33).person==0);put(0,3,0,steel);
 assert(ray(p,d,33).person==-1);put(0,3,0,0);
 carN=1;cars[0]={{0,1,1},PI/2,0,amber,9,0,true,false};
 assert(ray(p,d,33).car==0);carN=0;
 held[17]=true;advance(30);put(0,4,0,steel);tap[1]=true;advance(1);
 assert(!people[0].down&&people[0].hp<100&&get(0,4,0));
 fresh();peopleN=1;people[0]={{0,1,-5},PI,0,0,2,white};
 auto leg=ray({.27f,1.64f,7},d,28);
 auto head=ray({0,4.14f,7},d,28);
 assert(leg.zone==2||leg.zone==3);assert(head.zone==1);
 hurtPerson(leg,d);assert(people[0].hp==77&&!people[0].down);
 advance(60);assert(people[0].p.z< -5.8f&&people[0].pain>0);
 hurtPerson(head,d);assert(people[0].down);
 puts("Limb damage, fleeing, head damage and physical joints passed");
 reset(false);soloKit.buy=0;for(int i=0;i<peopleN;i++)assert(!people[i].down);
 puts("All three weapons, obstacle occlusion, crouched shots and reset OK");
}

int main(){setbuf(stdout,NULL);
 mode=PLAY;reset(false);soloKit.buy=0;
 for(auto t:targets)assert(at(t.p));
 assert(carN==44&&peopleN==64);
 auto p=pl.p;advance(60);assert(pl.ground&&nearCar>=0);
 held['W']=true;advance(120);held['W']=false;printf("Walk %.2f-> %.2f\n",p.z,pl.p.z);assert(pl.p.z<p.z-6);
 tap[32]=true;advance(36);assert(pl.p.y>3);advance(145);assert(pl.ground);
 reset(false);soloKit.buy=0;tap['E']=true;advance(1);assert(driving>=0);held['W']=true;advance(130);held['W']=false;printf("Drive %.1f %.1f\n",pl.p.z,engine);assert(pl.p.z<12);
 tap['E']=true;advance(24);assert(driving<0);
 reset(false);assert(!soloKit.buy&&soloKit.items==255);soloDamage(500);assert(soloHP==100);assert(toss(FRAG)&&soloKit.owns(FRAG));reset(false);setGun(AUTO);pl.yaw=.59;pl.pitch=.21;
 held[1]=true;advance(104);held[1]=false;assert(ammo[1]<24&&score>0);
 printf("Automatic %d blocks\n",score);
 tap['R']=true;advance(200);assert(ammo[1]==30);
 tap['1']=true;advance(48);tap[1]=true;advance(64);assert(ammo[0]==11);
 tap['3']=true;advance(48);tap[1]=true;advance(120);
 printf("RPG %d blocks\n",score);assert(score>110);advance(300);assert(ammo[2]==1);
 reset(false);soloKit.buy=0;
 fill(120,1,120,7,20,7,0);fill(122,1,122,1,6,1,white);fill(121,7,121,3,4,3,white);
 int prev=clusterCursor;removeBlock(122,4,122);advance(2);
 printf("Column collapse %d blocks %d clusters\n",score,clusterCursor-prev);assert(clusterCursor>prev&&score>=39&&!get(122,8,122));
 reset(true);soloKit.buy=0;advance(360);assert(frags==0);
 for(auto t:targets){explode(t.p,6);advance(20);}
 assert(frags==6&&mode==FINISHED);printf("Targets %d mode %d\n",frags,mode);
 mode=PLAY;reset(false);soloKit.buy=0;advance(300);
 clock_t begin=clock();
 for(int i=0;i<80;i++){
  explode({(i%2?1.f:-1.f)*(17+rf()*9),3+rf()*22,rr(77)},9.3);
  advance(15);
 }
 printf("80 explosions, blocks %d, clusters %d, %.2f sec\n",score,clusterCursor,(clock()-begin)/(float)CLOCKS_PER_SEC);
 for(int i=0;i<20;i++){reset(i%2);soloKit.buy=0;advance(90);assert(!score&&!nf&&pl.ground&&nearCar>=0);}
 reset(false);soloKit.buy=0;advance(2700);assert(freight);advance(3400);assert(!freight);
 reset(false);soloKit.buy=0;explode({0,11,RAIL+.5f},9.3);advance(50);assert(derailed);assert(carDrop[0]>0);printf("Bridge drops %.2f\n",carDrop[0]);
 reset(false);soloKit.buy=0;explode(cars[40].p+east*3,6.2f);advance(20);assert(cars[40].hp==0&&cars[40].p.y>1.3);
 reset(false);soloKit.buy=0;pl.p={19.5f,2,20.5f};assert(!body(pl.p));pl.yaw=PI/2;held['W']=true;advance(150);held['W']=false;printf("Stair height %.2f\n",pl.p.y);assert(pl.p.y>=9&&pl.p.y<=11);
 updateTests();puts("OK");
}
