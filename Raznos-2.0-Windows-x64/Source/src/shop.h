#pragma once
namespace Shop {
constexpr U mint=0x70e2c5,muted=0x9eb1bf;
int pressed=-1;
float denied;
Wallet& local(){return Net::playing?Net::unit[Net::me].kit:soloKit;}
bool usable(){
 return focused&&mode==PLAY&&driving<0&&local().buy>0&&(Net::playing?(Net::gotState&&!Net::dead()&&!Net::match.reason):soloHP>0);
}
void toggle(bool on){
 shopping=on;capture(!on&&mode==PLAY&&focused);denied=0;
 click=false;wheel=0;mdx=mdy=0;held[1]=tap[1]=held[2]=tap[2]=false;
}
void input(float dt){
 pressed=-1;denied=mx(0,denied-dt);
 if(shopping&&!usable()){toggle(false);return;}
 if(shopping&&(tap[27]||tap['B'])){tap[27]=false;toggle(false);return;}
 if(!shopping&&tap['B']&&usable())toggle(true);
 if(shopping)for(int j=0;j<8;j++)if(tap[49+j])pressed=j;
}
void choose(int id){
 if(!usable()||U(id)>7)return;
 auto& kit=local();
 if(!kit.owns(id)&&kit.cash<prices[id]){denied=1.5f;play(CHIP);return;}
 if(Net::playing&&!Net::hosting)Net::toSend.order=id+1;
 else{
  if(!purchase(id))return;
  if(Net::playing)Net::peers[0].actor.save();
 }
 play(CLICK);denied=0;if(id<4)toggle(false);
}
void balance(){
 float y=Net::playing&&Net::rule!=Net::FREE?151:score?156:106;
 if(local().buy<=0){
  rect(37,y,214,38,ink,.88,4);
  text("Кредиты",51,y+26,17,faded);text(num(local().cash),236,y+26,18,mint,0,1);
  int row=0;
  for(int j=4;j<8;j++)if(local().owns(j)){
   float top=y+44+row++*36;
   rect(37,top,214,32,ink,.92,3);rect(41,top+3,28,26,grenadeColor[j-4]);
    
#ifdef MOBILE
   text(num(j+1),55,top+22,17,ink,0,.5);
#else
   auto key=Bind::name(Bind::physical('1'+j));
   rect(41,top+3,75,26,grenadeColor[j-4]);
   text(key,78,top+22,13,ink,0,.5);
#endif
   text(grenadeName[j-4],121,top+22,15,snow);
  }
  return;
 }
 rect(37,y,214,44,ink,.88,4);
 rect(50,y+9,27,26,orange,1,2);
#ifdef MOBILE
 text("+",64,y+28,20,ink,0,.5f);
#else
 auto label=Bind::name(Bind::physical('B'));
 text(width(label,15)>26?"+":label,64,y+28,15,ink,0,.5f);
#endif
 text("Магазин",87,y+28,16);
 text(num(local().cash),236,y+29,19,mint,0,1);
}
void icon(int id,float x,float y){
 constexpr U darkMetal=0x597282,metal=0xa7bbc7,bright=0xdce9ea;
 auto block=[&](float a,float b,float w,float h,U c,float sl=0){rect(x+a,y+b,w,h,c,1,sl);};
 if(id==SIDEARM){
  block(-63,-20,119,24,metal);block(-63,-21,119,6,bright);
  block(-59,-26,7,5,bright);block(38,-26,12,5,bright);
  block(-51,4,91,9,darkMetal);block(31,8,29,39,metal,-11);block(30,45,33,6,darkMetal);
  block(-6,10,5,17,metal);block(-6,24,35,4,metal);block(9,11,6,9,orange,4);
  for(int j=0;j<5;j++)block(17+j*6,-12,3,14,darkMetal,3);
  block(-68,-16,5,13,darkMetal);
 }else if(id==AUTO){
  block(-125,-7,68,9,metal);block(-134,-11,19,17,darkMetal);block(-105,-24,5,20,metal);
  block(-83,-14,54,24,0xc28341);block(-82,-16,55,7,bright);
  for(int k=0;k<5;k++)block(-76+k*9,-4,4,12,0x765030);
  block(-28,-19,84,31,metal);block(-28,-19,84,6,bright);
  block(-26,12,24,32,darkMetal,7);block(-29,41,25,5,orange);
  block(26,12,17,30,metal,-8);block(55,-9,65,21,darkMetal);block(95,4,28,21,darkMetal,12);
  block(120,-10,7,37,metal);block(2,-29,30,11,darkMetal);block(9,-36,17,8,bright);
  block(5,13,22,4,orange);
 }else if(id==RPG){
  block(-80,-10,185,22,0x86a985);block(-80,-12,184,6,0xb7cc98);
  block(-26,-13,49,26,0xcd894f);block(103,-16,19,33,metal);
  for(int a=-1;a<=1;a+=2)block(a*55,-14,8,28,darkMetal);
  block(-81,-15,6,30,metal);block(33,11,14,30,darkMetal,-6);block(-39,11,12,22,metal);
  block(-32,-32,37,12,metal);block(-26,-23,8,14,darkMetal);
  for(int j=0;j<7;j++)block(-132+6*j,-3-2*j,6,6+4*j,0xb8cd97);
  block(-91,-15,6,30,orange);
 }else{
  block(-15,-8,98,20,darkMetal);block(80,-10,8,24,orange);
  for(int j=0;j<6;j++)block(2+j*12,-8,5,20,metal,4);
  block(-15,-22,8,48,orange);
  block(-85,-14,70,25,metal);block(-85,6,70,6,bright);
  point3(x-127,y-14,x-85,y-14,x-85,y+12,metal);
  line(x-126,y-13,x-85,y+10,4,bright);block(-78,-8,49,4,darkMetal);
 }
}
void overlay(){
 if(mode!=PLAY||(Net::playing?Net::dead():!soloHP))return;
 auto& kit=local();
 if(kit.buy>0&&!shopping){
  float x=W*.5f-202;
  rect(x,166,404,76,ink,.95,4);
  rect(x,238,404*cut(kit.buy/5),4,orange);
  text("ЗАКУПКА",x+17,198,25,orange,1);
#ifdef MOBILE
  text("Открыть магазин",x+17,226,17,snow);
#else
  text(prompt('B',"Магазин"),x+17,226,17,snow);
#endif
  text("Старт через",x+319,211,18,faded,0,1);
  text(num(1+int(kit.buy-.0001f)),x+363,221,50,snow,1,.5f);
 }
 if(smoked(eye,eye))rect(0,0,W,H,0x89929c,.95f);
 if(kit.blind>0)rect(0,0,W,H,0xe1e5eb,cut(kit.blind*1.25f)*.96f);
}
void draw(){
 if(!usable()){toggle(false);return;}
 float x=W*.5f-426;
 rect(0,0,W,H,0x07121b,.75);
 rect(x-38,42,928,816,0x101c25,.99);
 badge(x,94,27);text("МАГАЗИН",x+44,125,48,snow,1);
 text("СТАРТ ЧЕРЕЗ",x+398,89,14,muted,0,.5,1.3);
 text(num(1+int(local().buy-.0001f)),x+398,131,38,orange,1,.5);
 text("БАЛАНС",x+687,89,14,muted,0,1,1.3);
 text(num(local().cash),x+687,131,35,mint,1,1);
 if(Net::small("Закрыть",x+719,77,133,false,55)){toggle(false);return;}
 rect(x,153,852,4,0x324652);rect(x,153,852*cut(local().buy/5),4,orange);
 text("ОРУЖИЕ",x,188,16,muted,0,0,2);
 text("Выбери карточку или номер 1 — 8",x+852,188,17,faded,0,1);
 const char* names[]={"Пистолет","Автомат","РПГ","Нож"};
 const char* desc[]={"12 патронов","30 патронов","1 заряд","Ближний бой"};
 for(int i=0;i<4;i++){
  float a=x+(i%2)*434,b=204+(i/2)*187;
  bool own=local().owns(i),enough=local().cash>=prices[i],equipped=i==weapon,hot=over(a,b,418,174);
  U hi=equipped?orange:(own||enough?mint:muted);
  rect(a,b,418,174,hot?0x314757:0x20323f);
  rect(a,b,4,174,hot||equipped?orange:0x405766);
  rect(a+18,b+12,29,27,equipped?orange:0x425969);
  text(num(i+1),a+32,b+32,17,equipped?ink:snow,0,.5);
  text(names[i],a+60,b+32,21,snow);text(desc[i],a+398,b+32,16,muted,0,1);
  icon(i,a+209,b+79);
  rect(a+4,b+134,414,40,0x0d1822,.55);
  text(own?(equipped?"В руках":"В инвентаре"):num(prices[i]),a+21,b+161,18,hi);
  if(!equipped)text(own?"Взять":enough?"Купить":"Не хватает",a+396,b+161,17,hi,0,1);
  if((hot&&click)||pressed==i){click=false;choose(i);if(!shopping)return;}
 }
 text("ГРАНАТЫ",x,599,16,muted,0,0,2);
 text("Бросок доступен после старта",x+852,599,17,faded,0,1);
 for(int j=0;j<4;j++){
  int i=j+4;float a=x+j*216,b=615,c=a+102;
  bool own=local().owns(i),hot=over(a,b,204,151);
  U col=grenadeColor[j],hi=own||local().cash>=prices[i]?mint:muted;
  rect(a,b,204,151,hot?0x344c5c:0x20323f);rect(a,b,204,3,col);
  rect(a+12,b+13,26,25,col);text(num(i+1),a+25,b+32,16,ink,0,.5);
  text(grenadeName[j],a+47,b+32,17,snow);
  float w=j==0?38:j==2?26:32;
  rect(c-8,b+51,16,15,0x9caab3);rect(c-11,b+47,22,6,0xced9dc);
  rect(c-w/2,b+64,w,38,col);rect(c-w/2,b+79,w,10,0x384b54);
  if(j==0)for(int k=-1;k<=1;k++)rect(c-1+k*9,b+64,2,38,0x44583b);
  if(j==1)for(int k=-1;k<=1;k++)rect(c-2+k*8,b+69,4,5,ink);
  if(j==2)rect(c+5,b+46,17,6,0xf5c679,1,4);
  if(j==3)rect(c-16,b+98,32,5,0xa0abb4);
  rect(a,b+113,204,38,ink,.63);
  text(own?"Куплено":num(prices[i]),c,b+139,18,hi,0,.5);
  if((hot&&click)||pressed==i){click=false;if(!own)choose(i);}
 }
 text(denied>0?"Недостаточно кредитов":"До старта нельзя двигаться и стрелять.",x,820,18,denied>0?orange:faded);
#ifndef MOBILE
 text("Esc    Закрыть",x+852,820,17,orange,0,1);
#endif
}
}
