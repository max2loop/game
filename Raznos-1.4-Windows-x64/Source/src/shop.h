#pragma once
namespace Shop {
constexpr U mint=0x70e2c5,muted=0x9eb1bf;
int pressed=-1;
float denied;
Wallet& local(){return Net::playing?Net::unit[Net::me].kit:soloKit;}
bool usable(){
 return focused&&mode==PLAY&&driving<0&&(Net::playing?(Net::gotState&&!Net::dead()&&!Net::match.reason):soloHP>0);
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
 if(shopping)for(int j=0;j<4;j++)if(tap[49+j])pressed=j;
}
void choose(int id){
 if(!usable()||U(id)>3)return;
 auto& kit=local();
 if(!kit.owns(id)&&kit.cash<prices[id]){denied=1.5f;play(CHIP);return;}
 if(Net::playing&&!Net::hosting)Net::toSend.order=id+1;
 else{
  if(!purchase(id))return;
  if(Net::playing)Net::peers[0].actor.save();
 }
 play(CLICK);toggle(false);
}
void balance(){
 float y=Net::playing&&Net::rule!=Net::FREE?151:score?156:106;
 rect(37,y,214,44,ink,.88,4);
 rect(50,y+9,27,26,orange,1,2);
 text("B",64,y+28,17,ink,0,.5f);text("Магазин",87,y+28,16);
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
void draw(){
 if(!usable()){toggle(false);return;}
 float x=W*.5f-426;
 rect(0,0,W,H,0x07121b,.75);
 rect(x-38,71,928,758,0x101c25,.99);
 badge(x,132,27);text("МАГАЗИН",x+44,162,52,snow,1);
 text("БАЛАНС",x+687,124,14,muted,0,1,1.3);
 text(num(local().cash),x+687,166,35,mint,1,1);
 if(Net::small("Закрыть",x+719,110,133,false,55)){toggle(false);return;}
 rect(x,190,852,2,0x324652);
 text("СНАРЯЖЕНИЕ",x,227,16,muted,0,0,2);
 text("Выбери карточку или нажми 1 — 4",x+852,227,17,faded,0,1);
 const char* names[]={"Пистолет","Автомат","РПГ","Нож"};
 const char* desc[]={"12 патронов","30 патронов","1 заряд","Ближний бой"};
 for(int i=0;i<4;i++){
  float a=x+(i%2)*434,b=247+(i/2)*223;
  bool own=local().owns(i),enough=local().cash>=prices[i],equipped=i==weapon,hot=over(a,b,418,207);
  U hi=equipped?orange:(own||enough?mint:muted);
  rect(a,b,418,207,hot?0x314757:0x20323f);
  rect(a,b,4,207,hot?orange:equipped?orange:0x405766);
  rect(a+18,b+15,29,27,equipped?orange:0x425969);
  text(num(i+1),a+32,b+35,17,equipped?ink:snow,0,.5);
  text(names[i],a+60,b+36,23,snow);text(desc[i],a+398,b+35,16,muted,0,1);
  icon(i,a+209,b+98);
  rect(a+4,b+159,414,48,0x0d1822,.55);
  text(own?(equipped?"В руках":"В инвентаре"):num(prices[i]),a+21,b+191,20,hi);
  if(!equipped)text(own?"Взять":enough?"Купить":"Не хватает",a+396,b+190,18,hi,0,1);
  if((hot&&click)||pressed==i){click=false;choose(i);if(!shopping)return;}
 }
 if(denied>0)text("Недостаточно кредитов",x,727,20,orange);
 else text(!Net::playing||Net::rule==Net::FREE?"Свободная покупка за стартовые кредиты.":Net::roundMode()?"Победа  +2000     Поражение  +1200     Устранение  +600":"Устранение  +600     Возрождение  +500",x,727,19,faded);
 text(Net::playing&&!Net::practice?"Матч продолжается, пока открыт магазин.":"Игра приостановлена.",x,779,17,muted);
 text("B  /  Esc    Закрыть",x+852,779,17,orange,0,1);
}
}
