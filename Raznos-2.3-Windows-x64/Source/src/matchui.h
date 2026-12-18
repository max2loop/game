const char* description(int r){
 return r==FREE?"Свободная игра с разрушениями.":r==PLANT?"Точки A и B. До трёх побед в раундах.":r==DUO?"Команды 2 на 2. Только точка A.":"Каждый за себя. До 15 очков или 5 минут.";
}
void preview(){
 if(rooftop==bool(mapId))return;
 rooftop=mapId;reset(false);
}
void botSwitch(float x,float y,float w){
 if(rule==FREE)return;
 bool hot=hosting&&over(x,y,w,43);
 if(hot&&click){click=false;if(setBots(!botsOn()))play(CLICK);}
 bool on=botsOn();
 U accent=on?orange:0xb6c4ce;
 rect(x,y,w,43,hot?0x405463:hosting?0x283943:0x1d2b37);
 text("Боты",x+13,y+28,18,snow);
 text(on?"Вкл":"Выкл",x+w-67,y+28,17,accent,0,1);
 rect(x+w-56,y+11,43,21,on?orange:0x586b77);
 rect(x+w-(on?31:53),y+14,15,15,on?ink:snow);
}
void quickUI(){
 float x=mx(46,W*.058f);
 grad(0,0,x+750,H,0x07121b,.98,0);
 rect(x-30,55,556,788,0x0d1b25,.94);
 badge(x,102,24);text("БЫСТРАЯ ИГРА",x+37,139,49,snow,1);
 text("КАРТА",x,198,16,faded,0,0,2);
 for(int j=0;j<2;j++)if(small(j?"Высота 47":"Северный район",x+j*252,217,243,j==mapId,60)){
  mapId=j;preview();
 }
 text("РЕЖИМ",x,333,16,faded,0,0,2);
 for(int k=0;k<4;k++){
  int j=(k+1)%4;float y=351+65*k;bool hot=over(x,y,495,58),on=j==rule;
  rect(x,y,495,58,on?0x31434c:hot?0x31404c:0x1e2d38);
  if(on)rect(x,y,5,58,orange);
  text(title(j),x+21,y+37,21,on?orange:snow);
  text(j==FREE?"Соло":botChoice==0?"Тренировка":j==DM?"6 игроков":j==PLANT?"5 на 5":"2 на 2",x+474,y+37,17,faded,0,1);
  if(hot&&click){click=false;rule=j;play(CLICK);}
 }
 botSwitch(x,663,187);
 text(rule!=FREE&&!botsOn()?(roundMode()?"Тренируй установку и обезвреживание.":"Изучай карту в одиночку."):description(rule),x,640,19);
 if(rule==FREE)text("Без соперников",x,691,17,faded);
 else text(!botsOn()?"Без соперников":roundMode()?prompt('F',"Действие на точке"):"Возрождение через 2,5 с",x+495,691,17,faded,0,1);
 if(button("Назад",x,736,183,2)){cancel();return;}
 if(button("Начать игру",x+199,736,289,1)||tap[13])startMatch();
 if(W>1110){
  grad(600,638,W-600,262,0x07121b,0,.68,true);
  shadeText(level(),W-72,780,60,snow,1,1);
  shadeText(mapId?"Крыша строящегося небоскрёба":"Улицы города и эстакада",W-72,818,21,snow,0,1);
 }
}
void teamPanel(float x){
 for(int t=0;t<2;t++){
  float a=x+t*396,b=a+(t?68:0);
  U color=teamColor[t];int pick=t+1;
  bool chosen=peers[me].choice==pick,hot=over(b,478,316,39);
  bool full=reserved(pick,me)>=maxSeats()/2;
  rect(b,478,316,39,chosen?color:hot?0x405463:0x283943);
  rect(b,478,5,39,color);
  text(t?"Бирюзовая":"Оранжевая",b+15,504,18,chosen?ink:color);
  text(chosen?"Выбрана":full?"Занято":"Выбрать",b+301,503,16,chosen?ink:snow,0,1);
  if(hot&&click){click=false;if(pickTeam(me,pick))play(CLICK);}
  int row=0;
  for(int j=0;j<NPLAY;j++)if(peers[j].here&&unit[j].team==t){
   float y=525+row++*32;
   rect(a,y,384,29,j==me?0x354956:0x24343f);rect(a,y,5,29,color);
   text(peers[j].name,a+15,y+21,17,snow);
   if(j==me||!j)text(j==me?(j?"Ты":"Ты • Хост"):"Хост",a+370,y+21,16,color,0,1);
  }
  for(;row<maxSeats()/2;row++){
   float y=525+row*32;rect(a,y,384,29,0x1b2a34);
   text("Свободно",a+15,y+21,16,faded);
  }
 }
 if(small("Авто",x+325,478,130,!peers[me].choice,39))pickTeam(me,0);
 if(rule==DUO){
  text("Выбери один цвет с другом, чтобы играть вместе.",x,628,18,snow);
  text(botsOn()?"Свободные места займут боты.":"Без ботов в каждой команде нужен хотя бы один игрок.",x,661,17,faded);
 }
}
void lobbyUI(){
 if(practice){preview();quickUI();return;}
 float x=(W-780)*.5f;top(x,"КОМНАТА");
 char v[20];groups(invite,v);text(v,x,241,29,snow,0,0,1.3);
 if(small(copyTime>0?(copied?"Скопировано":"Перепиши код"):"Копировать",x+568,198,212,true,51))copyInvite();
 text(relay?"Через сервер":ip==0x7f000001?"Только на этом устройстве":"Прямое подключение",x,279,16,faded);
 text("КОД ПРИГЛАШЕНИЯ",x+780,279,14,faded,0,1,1.5);
 float w[]={169,216,178,190},off=0;
 for(int k=0;k<4;k++){
  if(small(title(k),x+off,304,w[k],rule==k,50)&&hosting){
   if(k==DUO&&count()>4)status("Для этого режима в комнате должно быть до 4 игроков.");
   else{notice[0]=0;changeRule(k);}
  }
  off+=w[k]+9;
 }
 for(int j=0;j<2;j++)if(small(j?"Высота 47    /    Крыша":"Северный район    /    Город",x+j*395,364,385,mapId==j,50)&&hosting){
  mapId=j;notice[0]=0;roster();
 }
 text("Лимит игроков",x,455,19,snow);
 if(hosting){
  if(small("-",x+169,425,50,false,43)&&!setLimit(cap()-1))
   status(cap()==2?"Минимальный лимит — 2 игрока.":"Лимит не может быть меньше числа игроков в комнате.");
  if(small("+",x+295,425,50,false,43)&&!setLimit(cap()+1))
   status(rule==DUO?"В «Напарниках» максимум 4 игрока.":"В комнате максимум 10 игроков.");
 }
 text(num(cap()),x+257,455,23,orange,0,.5f);
 botSwitch(x+364,425,185);
 text(roundMode()&&botsOn()?(rule==DUO?"2 на 2":"5 на 5"):"Игроки",x+648,454,18,faded,0,1);
 text(num(count()),x+704,455,20,orange,0,1);text("/",x+715,455,18);text(num(cap()),x+773,455,20,snow,0,1);
 if(roundMode())teamPanel(x);else{
 int row=0;
 for(int pass=0;pass<2;pass++)for(int j=0;j<NPLAY&&row<cap();j++)if(peers[j].here==(pass==0)){
  float xx=x+396*(row%2),yy=481+40*(row/2);row++;
  bool member=peers[j].here;
  rect(xx,yy,384,35,member?0x263843:0x1b2a34);
  rect(xx,yy,5,35,member?jersey(j):0x394751);
  if(member){
   text(peers[j].name,xx+20,yy+24,18,snow);
   if(!j||j==me)text(j==me?(j?"Ты":"Ты • Хост"):"Хост",xx+364,yy+23,16,jersey(j),0,1);
  }else text("Свободно",xx+20,yy+24,17,0x8c9fa7);
 }
 }
 if(button(hosting?"Закрыть комнату":"Выйти",x,697,315,2)){cancel();return;}
 if(hosting){
  if(button("Начать игру",x+393,697,382,1)||tap[13])startMatch();
 }else text("Ждём старта от создателя",x+778,739,21,orange,0,1);
 const char* info=roundMode()?"Оранжевые начинают в атаке. После раунда команды меняются сторонами.":
  rule==FREE?"Лимит включает создателя. По коду можно войти и после старта.":
  !botsOn()?"Только игроки. Для старта нужны хотя бы два человека, включая создателя.":
  rule==DM?"Боты займут свободные места. Друзья могут заменить их по ходу матча.":
  "Лимит включает создателя. Свободные места в командах займут боты.";
 text(notice[0]?notice:info,x,802,16,notice[0]?orange:faded);
}
void healthUI(int hp,float hurt){
 U c=hp<=25?0xff5945:hp<=50?orange:0x63e2c5;
 if(hurt>0){
  grad(0,0,W*.17f,H,0xfa3423,hurt*.86f,0);grad(W*.83f,0,W*.17f,H,0xfa3423,0,hurt*.86f);
 }
 rect(37,32,214,65,ink,.88,5);
 rect(58,54,23,7,c);rect(66,46,7,23,c);
 text(num(hp),94,76,39,snow,1);text("HP",220,73,18,c,0,1,1.2);
 for(int k=0;k<10;k++){
  rect(52+k*18.6f,84,16,5,0x52636c);
  rect(52+k*18.6f,84,16*cut((hp-k*10)*.1f),5,c);
 }
}
void respawnUI(float t){
 float c=W*.5f;
 rect(c-197,494,394,54,ink,.91,4);
 text("Возрождение через",c-153,529,21);
 text(num(int(mx(0,t)+.99f)),c+100,530,23,orange);text("с",c+130,529,21);
}
void board(){
 float x=W*.5f-314,y=count()>8?167:202;
 rect(x-22,y-45,672,109+count()*53,ink,.96);
 badge(x,y-14,22);text(title(rule),x+37,y+4,25,snow);
 text(level(),x+626,y+2,18,faded,0,1);
 text("ИГРОК",x+17,y+44,15,faded,0,0,1.4);
 text("HP",x+339,y+44,15,faded,0,1);text("ОЧКИ",x+468,y+44,15,faded,0,1);text("СМЕРТИ",x+605,y+44,15,faded,0,1);
 bool done[NPLAY]={};
 for(int row=0;row<count();row++){
  int id=-1;
  for(int j=0;j<NPLAY;j++)if(peers[j].here&&!done[j]){
   if(id<0||(roundMode()&&unit[j].team<unit[id].team)||((!roundMode()||unit[j].team==unit[id].team)&&unit[j].kills>unit[id].kills))id=j;
  }
  if(id<0)break;
  done[id]=true;float a=y+57+row*53;
  rect(x,a,627,48,id==me?0x344953:0x1c2b36);rect(x,a,5,48,jersey(id));
  text(peers[id].name,x+17,a+32,19,jersey(id));
  bool hidden=enemy(me,id)&&!match.reason;
  text(hidden?"—":num(unit[id].hp),x+339,a+32,19,faded,0,1);
  text(num(unit[id].kills),x+468,a+32,22,snow,0,1);
  text(num(unit[id].losses),x+605,a+32,20,faded,0,1);
 }
}
void marks(){
 for(int i=0;i<sites();i++){
  if(match.armed>=0&&match.armed!=i)continue;
  V d=site(i)+up*4.8f-eye;float z=-dot(view.z,d);
  float x=W*.5f+dot(view.x,d)*450/tan(lens*.5f)/mx(z,.3f);
  float y=450-dot(view.y,d)*450/tan(lens*.5f)/mx(z,.3f);
  if(z<1.6f||d.len()<9)continue;
  x=cut(x,40,W-40);y=cut(y,174,715);
  if(ab(x-W*.5f)<38&&ab(y-450)<38)y=382;
  U color=match.armed>=0?0xff6047:i?0x40d8e5:orange;
  rect(x-18,y-25,36,36,ink,.93,2);text(i?"B":"A",x,y+2,25,color,0,.5f);
  point3(x-9,y+13,x+9,y+13,x,y+21,color);
 }
}
void matchHUD(){
 float c=W*.5f;
 auto& m=match;auto& self=unit[me];
 if(rule!=FREE){
  int t=int(mx(0,m.remaining)+.99f);
  U clock=m.armed>=0||t<=10?0xff7050:snow;
  rect(c-159,29,318,58,ink,.93,5);
  text(num(t/60),c-25,68,31,clock,1,1);text(":",c-17,67,26,clock);
  text(num(t%60,2),c-2,68,31,clock,1);
  if(roundMode()){
   for(int a=0;a<2;a++){
    float x=c+(a?105:-105);
    rect(x-46,34,92,48,teamColor[a],.17);
    text(num(m.wins[a]),x,69,32,teamColor[a],1,.5f);
    if(a==self.team)rect(x-43,82,86,4,teamColor[a]);
   }
   marks();
   bool attack=self.team==m.attacker;
   const char* task=m.armed>=0?(attack?"Бомба установлена • Защити точку":"Бомба установлена • Обезвредь её"):
    attack?(m.carrier==me?(rule==DUO?"У тебя бомба • Иди к A":"У тебя бомба • Иди к A или B"):"Атака • Прикрой напарника"):
    rule==DUO?"Защита • Удерживай A":"Защита • Удерживай A и B";
   if(soloTraining()&&m.armed>=0)task=m.waitRelease?"Отпусти F, чтобы перейти к обезвреживанию":"Тренировка • Обезвредь бомбу";
   if(!m.reason&&!dead())hintBox(task,123);
   if(!m.reason&&eligible(me)){
    hintBox(prompt('F',m.armed<0?"Удерживай для установки":"Удерживай для обезвреживания"),572);
    rect(c-144,596,288,6,ink);rect(c-144,596,288*(m.working==me?m.progress:0),6,orange);
   }
  }else{
   text(num(self.kills),c-106,69,34,orange,1,.5f);
   text("/ 15",c+99,68,26,snow,0,.5f);
   if(self.shield>0)hintBox("Защита при возрождении",128);
  }
  rect(38,107,214,36,ink,.84,3);
  text(soloTraining()?"Тренировка":rule==DM?"Бой насмерть":rule==DUO?(count()==4?"Напарники  2 × 2":"Напарники"):"Закладка бомбы",54,132,17);
 }
 if(dead()&&!m.reason){
  if(roundMode()){
   hintBox("Ты выбыл до следующего раунда",508);
   if(watch>=0){hintBox("Наблюдение за союзником",565);hintBox(peers[watch].name,611);}
  }else respawnUI(self.respawn);
 }
 if(m.reason){
  if(m.finished&&rule==DM&&m.winner>=0&&peers[m.winner].here){
   rect(c-225,393,450,47,ink,.96,4);
   text("Лидер",c-193,424,18,faded);
   text(peers[m.winner].name,c-109,424,20,jersey(m.winner));
   text(num(unit[m.winner].kills),c+194,425,22,orange,0,1);
  }
  bool win=m.winner==(rule==DM?me:self.team);
  rect(c-300,226,600,157,ink,.96,8);
  text(soloTraining()?(m.finished?"КОНЕЦ ТРЕНИРОВКИ":"КОНЕЦ РАУНДА"):m.winner<0?"НИЧЬЯ":win?(m.finished?"ПОБЕДА":"РАУНД ВЫИГРАН"):(m.finished?"ПОРАЖЕНИЕ":"РАУНД ПРОИГРАН"),c,294,46,win?0x61e6c6:orange,1,.5f);
  text(m.reason==DISARMED?"Бомба обезврежена":m.reason==DETONATED?"Бомба взорвалась":m.reason==TIMEOUT?"Время вышло":m.reason==FORFEIT?"Команда вышла":m.reason==FRAG_LIMIT?"Набрано 15 очков":soloTraining()?"Ты выбыл":"Команда соперников выбыла",c,333,20,snow,0,.5f);
  text(m.finished?(practice?"Возврат к выбору режима":"Возврат в лобби"):soloTraining()?"Следующая попытка":"Следующий раунд со сменой сторон",c,364,16,faded,0,.5f);
  rect(c-300,380,600*cut(m.intermission/(m.finished?6.f:4.f)),4,orange);
 }
 // One short-lived damage total per opponent, including splash damage.
 int lineNo=0;
 for(int i=0;i<NPLAY;i++){
  const auto& hit=self.dealt[i];
  if(!hit.hp||hit.time<=0||!peers[i].here)continue;
  float x=c+45,y=417+lineNo++*35-10*(1-hit.time);
  float opacity=cut(hit.time*5);
  rect(x,y-23,100,30,ink,.88f*opacity,3);
  text("-",x+9,y,20,orange,0,0,0,opacity);
  text(num(hit.hp),x+58,y,23,orange,0,1,0,opacity);
  text("HP",x+66,y,16,snow,0,0,0,opacity);
  shadeText(peers[i].name,x+110,y-2,16,snow);
 }
 if(held[9])board();
}
