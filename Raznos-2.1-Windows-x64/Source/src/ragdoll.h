#pragma once
// Particle joints, distance constraints and contact with the editable voxel grid.
struct Doll {
 V p[13],prev[13];
 float age,carry;
 bool started;
 void start(V base,float yaw,V push,float low=0){
  age=carry=0;started=true;
  V right=side(yaw),dir=front(yaw);
  p[0]=base+up*(1.4f-.8f*low);p[1]=base+up*(2.49f-1.11f*low)+dir*(.26f*low);
  p[2]=p[1]+up*.65f;
  for(int s=0;s<2;s++){
   int a=3+5*s;V r=right*(s?1:-1);
   p[a]=p[1]+r*.64f;p[a+1]=p[a]-up*.57f+r*.17f;
   p[a+2]=p[a+1]-up*.47f+dir*.32f;
   p[a+3]=base+up*.77f+r*.29f+dir*(.12f+.47f*low);
   p[a+4]=base+up*.26f+r*.32f+dir*(s?.15f:-.15f);
  }
  for(int j=0;j<13;j++){
   float high=cut((p[j].y-base.y)*.34f);
   prev[j]=p[j]-(push*(1+high*5)+up*(high*1.35f)+right*sn(j*9.f)*.85f)/90;
  }
 }
 void link(int a,int b,float length,float stiffness=1){
  V d=p[b]-p[a];float l=mx(.0001f,d.len());
  V fix=d*((l-length)*.5f*stiffness/l);p[a]+=fix;p[b]-=fix;
 }
 void contact(int j){
  V& v=p[j];float r=j==2?.44f:j<2?.33f:.21f;
  for(int axis=0;axis<3;axis++){
   V n=axis==0?up:axis==1?east:south;
   float t=dot(v,n);
   if(at(v-n*r)){
    v+=n*(fl(t-r)+1+r-t);
    V vel=v-prev[j];prev[j]=v-(vel-n*dot(n,vel))*.69f;
   }else if(at(v+n*r)){v+=n*(fl(t+r)-r-t);prev[j]=v;}
  }
 }
 void step(float dt){
  if(!started||p[0].y< -12)return;
  if(age>3&&at(p[0]-up*.37f)&&at(p[2]-up*.52f))return;
  carry+=mn(dt,.07f);
  while(carry>=1.f/90){
   carry-=1.f/90;age+=1.f/90;
   for(int j=0;j<13;j++){V v=p[j];p[j]+=(v-prev[j])*.992f-up*(31.f/8100);prev[j]=v;}
   for(int it=0;it<5;it++){
    link(0,1,1.08);link(1,2,.65);link(0,2,1.68,.7);link(3,8,1.28);
    for(int k=3;k<=8;k+=5){
     link(1,k,.64);link(0,k,1.25);link(k,2,.90);
     link(k,k+1,.62);link(k+1,k+2,.61);
     link(0,k+3,.75);link(k+3,k+4,.64);
     link(k,k+3,1.81,.65);link(k==3?8:3,k+3,1.98,.65);
     if((p[k+2]-p[k]).len2()<.32f)link(k,k+2,.57);
     if((p[k+4]-p[0]).len2()<.86f)link(0,k+4,.93);
    }
    link(6,11,.63,.35);
    for(int j=0;j<13;j++)contact(j);
   }
  }
 }
 void draw(U color,bool armor){
  if(!started||p[0].y< -12)return;
  V y=(p[1]-p[0]).unit(),z=cross(p[8]-p[3],y).unit(),x=cross(y,z);
  Frame f={(p[0]+p[1])*.5f,x,y,z};
  box(f,{},{1.07,1.32,.64},color);
  f.p=p[2];box(f,{},{.86,.87,.82},armor?dark:0xe6a16c);
  box(f,{0,.28,0},{.91,.37,.88},armor?color:0x493729);
  if(armor)box(f,{0,-.08,-.42},{.76,.22,.07},0x55b4cb);
  for(int k=3;k<=8;k+=5){
   rod(p[k],p[k+1],.38,color);rod(p[k+1],p[k+2],.34,color);
   cube(p[k+2],uni(.36),armor?dark:0xe6a16c);
   rod(p[0]+x*(k==3?-.26f:.26f),p[k+3],.45,0x24384b);
   rod(p[k+3],p[k+4],.42,0x2d4556);cube(p[k+4],{.48,.35,.57},dark);
  }
 }
};
Doll fallen[65];
