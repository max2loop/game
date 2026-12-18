#pragma once
// The floor slab and the lift foundations are structural anchors.
constexpr U slab=0x08b5b2aa, stripe=0x08e7a225;
void makeRoof(){
 seed=61792;memset(cells,0,sizeof(cells));memset(dirty,1,sizeof(dirty));carN=peopleN=propN=0;driving=-1;
 constexpr int y=DECK;
 fill(-47,y-2,-38,94,2,76,slab);
 for(int x=-47;x<47;x++)for(int z=-38;z<38;z++){
  bool edge=iabs(x)>=45||iabs(z)>=36;
  U c=edge?((x+z+95)%6<3?stripe:0x08273039):((x+50)%12==0||(z+40)%12==0)?0x08919290:slab;
  put(x,y-1,z,c);
 }
 for(int s=-1;s<=1;s+=2){
  // Paired construction lifts, formwork, and passages under the girders.
  for(int j=-1;j<=1;j+=2){
   int x=s*17,z=j*13;
   fill(x-2,y,z-1,4,13,2,0xa5a39b);
   fill(x-2,y+2,z-1,4,1,2,j==1?0x04944829:0x0413767c);
   fill(x-1,y+13,z-1,2,2,1,steel);
   fill(s*40-1,y,j*24-1,2,14,2,0x04ae4d2a);
   fill(s*40-1,y+13,j*24-1,2,1,2,0xffac27);
   fill(s*40-1,y,j*11-1,2,10,2,steel);
   // Corrugated containers. The two sides of the site use different paint.
   x=s*27;z=18*j;
   U col=s<0?0x04be5327:0x04177683;
   fill(x-6,y,z-3,12,5,6,col);
   for(int a=-6;a<6;a++)if((a+6)%3==0)fill(x+a,y,z-3,1,5,6,s<0?0x04953b20:0x04195561);
   fill(x-6,y+4,z-3,12,1,6,0x04dbd1b5);
   fill(x-6,y+2,z-3,12,1,6,col);
   // Plywood stacks between the central routes and the objective.
   x=19*s;z=6*j;
   fill(x-3,y,z-2,6,3,4,0x02b6793f);
   for(int a=-2;a<=1;a+=3)fill(x+a,y,z-2,1,3,4,steel);
   fill(38*s-2,y,6*j-1,4,3,2,0x04a8abb0);
   // Cover at the spawns, leaving a lane around either end.
   fill(8*s-4,y,j*25-1,8,4,2,0x8e9396);
   fill(8*s-4,y+2,j*25-1,8,1,2,0x04e6aa2b);
  }
  fill(17*s-1,y+11,-13,2,2,26,0x04ba5129);
  fill(40*s-1,y+12,-25,2,2,50,0x04a94825);
  fill(-41,y+12,s*24-1,82,2,2,0x04b85129);
  for(int j=-1;j<=1;j+=2)fill(17*s-1,y,24*j-1,2,13,2,0x048e4532);
  // Exposed columns with an unfinished upper landing reached by two staircases.
  fill(6*s-2,y,-5,4,10,10,0x989d9a);
  fill(6*s-2,y+3,-5,4,1,10,0x0434434a);
  fill(6*s-1,y+10,-4,1,4,1,steel);fill(6*s-1,y+10,3,1,3,1,steel);
  for(int j=0;j<7;j++)fill(-2,y,s*(14-j),4,j+1,1,0x04748084);
  fill(-6,y+6,s*6-1,12,1,3,0xa0a5aa);
  fill(5*s-1,y,s*6-1,2,7,3,0x04536568);
  fill(6*s-2,y+7,-2,4,2,4,0x04d69528);
  for(int j=-34;j<=34;j+=8)if(iabs(j)>10)fill(s*46,y,j,1,2,5,0xeaa623);
  for(int j=-44;j<=40;j+=8)if(iabs(j)>8)fill(j,y,s*37,5,2,1,0x04d99e25);
 }
 fill(-5,y+6,-5,10,1,10,0xafafab);
 // Deck markings for the two work zones.
 for(int i=0;i<Net::sites();i++){
  V zone=Net::roofSite(i);int x=int(zone.x),z=int(zone.z);
  U col=i?0x081d8999:0x08e66b25;
  for(int d=-7;d<=7;d++)for(int s=-1;s<=1;s+=2){
   put(x+d,y-1,z+7*s,col);put(x+7*s,y-1,z+d,col);
  }
  const int bits[2][5]={{2,5,7,5,5},{6,5,6,5,6}};
  for(int a=0;a<3;a++)for(int b=0;b<5;b++)if(bits[i][b]&(4>>a))put(x-1+a,y-1,z+b-2,col);
 }
}
void skyline(){
 // Set the deck well above the streets, with a second layer of distant towers.
 cube({0,-76,0},{93,218,75},0x556773);
 for(int h=0;h<26;h++){
  cube({0,32.f-h*7,0},{93.7f,1.3,75.6f},0x818c96);
 }
 cube({0,-146,0},{680,1,680},0x718493);
 for(int i=0;i<118;i++){
  U k=hash(i+881);float a=TAU*(i%43)/43.f+(i/43)*.071f;
  float dist=100+(i/43)*67+(k%26);V p=front(a)*dist;
  float y= -67+float((k>>8)%117)+(i/43)*17;
  if(i%11==3)y+=48;
  float w=12+(k%15),d=14+(k>>9)%13;
  U paint=i%4==0?0x386479:i%4==1?0x496a84:i%4==2?0x738a94:0x465b70;
  cube(p+up*((y-146)*.5),{w,y+146,d},paint);
  for(int j=0;j<27;j++){
   if(y-j*5< -142)break;
   cube(p+up*(y-j*5),{w+.26f,1.1f,d+.26f},i%3?0x9ca6a8:0x344354);
  }
  for(int s=-1;s<=1;s+=2)cube(p+up*((y-146)*.5)+east*(s*(w*.5f-1)),{1.8f,y+146,d+.4f},0x9ea9b0);
  cube(p+up*(y+1),{w*.69f,3.8f,d*.68f},0x87959e);
  if(i%3==0){cube(p+up*(y+7),{.5,12,.5},steel);cube(p+up*(y+13),{.72,.8,.72},0xff3519,1);}
 }
 // Two lattice tower cranes with counterweights, cables, cabins and suspended hooks.
 for(int k=0;k<2;k++){
  V p=k?xyz(52,0,-18):xyz(-54,0,23);float y=k?67:76;
  Frame c=frame(p,k?-.53f:2.81f);
  auto bar=[&](V a,V b,float w,U col){rod(c.at(a),c.at(b),w,col);};
  U gold=0xffac1b,deep=0xc47212;
  for(int s=-1;s<=1;s+=2)for(int t=-1;t<=1;t+=2){
   box(c,{s*2.f,(y-57)*.5f,t*2.f},{.56f,y+57,.56f},gold);
   for(int j=0;j<21;j++){
    float a=y-j*6;
    bar({2.f*s,a,2.f*t},{-2.f*s,a-6,2.f*t},.24,gold);
    bar({2.f*s,a,2.f*t},{2.f*s,a-6,-2.f*t},.24,deep);
   }
  }
  for(int s=-1;s<=1;s+=2){
   box(c,{-19,y,1.6f*s},{84,.48,.48},gold);
   for(int j=0;j<21;j++){
    float x=23-4*j;
    bar({x,y,1.6f*s},{x-2,y+3,0},.26,gold);
    bar({x-2,y+3,0},{x-4,y,1.6f*s},.26,gold);
   }
  }
  bar({-61,y+3,0},{23,y+3,0},.45,gold);
  bar({-5,y,0},{0,y+12,0},.58,deep);bar({4,y,0},{0,y+12,0},.58,deep);
  bar({0,y+12,0},{-58,y+3,0},.18,steel);bar({0,y+12,0},{20,y+3,0},.18,steel);
  box(c,{18,y-2,0},{8,4,5},0x73787b);box(c,{-4,y-2,2},{4,4,3},gold);
  box(c,{-4,y-1.6f,2},{4.2,2.1,3.2},0x245774);
  box(c,{0,y+12,0},{.9,.9,.9},0xff3814,1);
  bar({-37,y,0},{-37,52,0},.13,steel);box(c,{-37,51.8,0},{1.6,2,1.6},gold);
  box(c,{-37,50,0},{.6,1.9,.6},steel);
 }
 for(int j=-1;j<=1;j+=2)for(int s=-1;s<=1;s+=2){
  V p=xyz(s*17,DECK+13,j*13);
  if(at(p-up*.5f))for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2)cube(p+V{1.4f*a,1.5f,.69f*b},{.15f,3.3f,.15f},0x723e2a);
 }
}
