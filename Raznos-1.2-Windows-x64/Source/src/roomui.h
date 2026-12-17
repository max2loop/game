#pragma once
namespace Net {
#ifdef WIN
extern "C" {
 int OpenClipboard(void*);int CloseClipboard();int EmptyClipboard();
 void* GetClipboardData(U);void* SetClipboardData(U,void*);
 void* GlobalAlloc(U,Size);void* GlobalFree(void*);Size GlobalSize(void*);
 void* GlobalLock(void*);int GlobalUnlock(void*);
}
void* windowHandle;
bool copyCode(){
 char s[20];groups(invite,s);
 void* data=GlobalAlloc(2,40);if(!data)return false;
 auto dst=(unsigned short*)GlobalLock(data);if(!dst){GlobalFree(data);return false;}
 for(int j=0;j<20;j++)dst[j]=(unsigned short)s[j];GlobalUnlock(data);
 bool ok=false;if(OpenClipboard(windowHandle)){
  ok=EmptyClipboard()&&SetClipboardData(13,data)!=nullptr;CloseClipboard();
 }
 if(!ok)GlobalFree(data);return ok;
}
void clipboard(char* s){
 int n=0;if(OpenClipboard(windowHandle)){
  void* data=GetClipboardData(13);
  if(data){
   Size size=GlobalSize(data)/2;const auto* u=(const unsigned short*)GlobalLock(data);
   if(u){for(Size j=0;j<size&&j<96&&u[j];j++)if(u[j]<128)s[n++]=char(u[j]);GlobalUnlock(data);}
  }
  CloseClipboard();
 }
 s[n]=0;
}
#else
char testClip[20];
bool copyCode(){groups(invite,testClip);return true;}
void clipboard(char* s){copyStr(s,testClip,96);}
#endif
int page,field;
float copyTime;bool copied;
void copyInvite(){copied=copyCode();copyTime=2.2f;}
void addKey(int c){
 char* dst=field==1?nickname:field==2?typedCode:serverIP;
 int cap=field==1?12:field==2?16:15;
 int n=strsize(dst);notice[0]=0;
 if(c==8){if(n)dst[n-1]=0;return;}
 if(n>=cap)return;
 if(c>='a'&&c<='z')c-=32;
 if(field==2){int k=digit(c);if(k<0)return;c=digits[k];}
 else if(field==3){if(c!='.'&&(c<'0'||c>'9'))return;}
 else if(!(c>='A'&&c<='Z')&&!(c>='0'&&c<='9')&&c!='-'&&c!='_')return;
 dst[n]=char(c);dst[n+1]=0;
}
void paste(){
 char s[97];clipboard(s);
 char* dest=field==1?nickname:field==2?typedCode:serverIP;
 if(!s[0]){status("Буфер обмена пуст.");return;}
 dest[0]=0;
 for(int i=0;s[i];i++)addKey(s[i]);
}
void typing(int key){
 if((mode==LOBBY_SCREEN||(mode==PAUSED&&playing))&&held[17]&&key=='C'){copyInvite();return;}
 if(mode!=ROOMS||waiting)return;
 if(key==9){field=field==1?(page==2?2:page==1?3:1):1;return;}
 if(held[17]&&key=='V'){if(page==2)field=2;paste();return;}
 if(!field||held[17])return;
 if(key>=96&&key<=105)key='0'+key-96;
 if(key==190||key==110)key='.';
 if(key==189)key='-';
 if(key==8||(key>='A'&&key<='Z')||(key>='0'&&key<='9')||key=='.'||key=='-')addKey(key);
}
void openMenu(){
 stop();readyNet();detect();localChoice=0;page=0;field=1;notice[0]=0;copyTime=0;
 mode=ROOMS;backTo=MENU;capture(false);typedCode[0]=0;
}
void cancel(){
 stop();mode=MENU;backTo=MENU;capture(false);reset(false);notice[0]=0;
}
bool small(const char* label,float x,float y,float w,bool active=false,float h=48){
 bool hot=over(x,y,w,h);
 rect(x,y,w,h,active?orange:hot?0x43545f:0x283943);
 text(label,x+w*.5f,y+h*.5f+6,18,active?ink:snow,0,.5f);
 if(hot&&click){click=false;play(CLICK);return true;}return false;
}
void edit(int which,const char* value,const char* ph,float x,float y,float w){
 bool on=field==which;bool hot=over(x,y,w,61);
 if(hot&&click){click=false;field=which;on=true;}
 rect(x,y,w,61,hot||on?0x243542:0x1d2b37);
 rect(x,y+59,w,2,on?orange:0x52636c);
 float size=which==2?23:21;
 text(value[0]?value:ph,x+17,y+39,size,value[0]?snow:0x8c9da6,0,0,which==2?1.8:0);
 if(on&&sn(tm*6)>0)rect(x+19+width(value,size,0,which==2?1.8:0),y+17,2,27,orange);
}
void top(float x,const char* title){
 rect(0,0,W,H,0x0b1621,.66);rect(x-56,67,892,766,0x101b23,.985);
 badge(x,121,26);text(title,x+45,150,51,snow,1);
 text("РАЗНОС   /   1.2",x+780,140,15,faded,0,1,1.8f);
 rect(x,180,780,2,0x334450);
}
void roomsUI(){
 float x=(W-780)*.5f;
 top(x,"СЕТЕВАЯ ИГРА");
 if(waiting){
  text(hosting?"Создаём комнату":"Подключение",W*.5,397,39,snow,0,.5f);
  for(int j=-2;j<3;j++)rect(W*.5f+j*37-12,450,24,5,orange,cut(.6f+sn(tm*6-j)*.4f));
  if(button("Отмена",x+238,688,303,2)){stop();notice[0]=0;}
  return;
 }
 for(int j=0;j<3;j++)if(small(j==0?"В одной сети":j==1?"Через сервер":"Войти по коду",x+j*263,209,254,j==page)){
  page=j;field=j==0?1:j==1?3:2;notice[0]=0;
 }
 text("ТВОЙ НИК",x,308,15,faded,0,0,1.8);
 edit(1,nickname,"Игрок",x,325,383);
 text("Латиница и цифры, до 12 знаков",x+413,364,18,faded);
 if(page==0){
  text("АДРЕС КОМПЬЮТЕРА",x,441,15,faded,0,0,1.8);
  char adr[16];ipText(addresses[localChoice],adr);
  rect(x,457,480,59,0x21313b);text(adr,x+19,495,23);
  if(small("Сменить сеть",x+496,457,284,false,59)){localChoice=(localChoice+1)%addressCount;notice[0]=0;}
  text(addresses[localChoice]==0x7f000001?"Этот адрес работает только на этом ПК.":"Для друзей в общей сети Wi-Fi или Ethernet.",x,570,21);
  text("Создай комнату и отправь другу код приглашения.",x,607,19,faded);
 }else if(page==1){
  text("IPv4 СЕРВЕРА",x,441,15,faded,0,0,1.8);
  edit(3,serverIP,"Введите адрес",x,457,480);
  if(small("Вставить",x+496,457,284,false,59)){field=3;paste();}
  text("Для игры из разных сетей нужен запущенный сервер.",x,570,20);
  text("В архиве есть Server/relay.py и инструкция. Гостю хватит кода.",x,607,18,faded);
 }else{
  char v[20];groups(typedCode,v);
  text("КОД ПРИГЛАШЕНИЯ",x,441,15,faded,0,0,1.8);
  edit(2,v,"XXXX-XXXX-XXXX-XXXX",x,457,528);
  if(small("Вставить",x+544,457,124,false,59)){field=2;paste();}
  if(small("Стереть",x+677,457,103,false,59)){typedCode[0]=0;field=2;notice[0]=0;}
  Key k;U endpoint;bool via;
  if(decode(typedCode,endpoint,k,via)){
   char adr[16];ipText(endpoint,adr);
   text(via?"Сервер":"Прямое соединение",x,570,20);text(adr,x+776,570,21,0x56eada,0,1);
  }else text("Введи 16 знаков или вставь код через Ctrl + V.",x,570,20);
  text("Используй приглашения только от знакомых.",x,607,19,faded);
 }
 if(notice[0])text(notice,x,659,18,0xffb05b);
 if(button("Назад",x,707,211,2)){cancel();return;}
 if(button(page==2?"Войти":"Создать комнату",x+368,707,407,1)||tap[13]){
  copyTime=0;
  if(page==2)join(typedCode);
  else if(page==1){U a=parseIP(serverIP);if(!a)status("Введи IPv4 сервера, на котором запущен relay.py.");else create(a,true);}
  else create(addresses[localChoice],false);
 }
}
void lobbyUI(){
 float x=(W-780)*.5f;top(x,"КОМНАТА");
 text("КОД ПРИГЛАШЕНИЯ",x,226,15,faded,0,0,1.7);
 char v[20];groups(invite,v);text(v,x,285,32,snow,0,0,1.5);
 if(small(copyTime>0?(copied?"Скопировано":"Перепиши код"):"Копировать",x+551,235,229,true,61))copyInvite();
 text(relay?"Через сервер":ip==0x7f000001?"Только на этом ПК":"Прямое подключение",x,341,17,faded);
 text("Песочница    /    Северный район",x+780,341,17,faded,0,1);
 rect(x,371,780,2,0x334450);text("ИГРОКИ",x,413,16,faded,0,0,2);
 text(num(count()),x+730,413,20,orange);text("/ 8",x+753,413,20);
 for(int j=0;j<8;j++){
  float xx=x+396*(j%2),yy=435+53*(j/2);
  bool member=peers[j].here;
  rect(xx,yy,384,46,member?0x263843:0x1b2a34);
  rect(xx,yy,4,46,member?colors[j]:0x394751);
  if(member){
   text(peers[j].name,xx+20,yy+30,width(peers[j].name,20)>239?18:20,snow);
   if(!j||j==me)text(j==me?(j?"Ты":"Ты • Хост"):"Хост",xx+364,yy+29,16,colors[j],0,1);
  }else text("Свободно",xx+20,yy+29,17,0x788b95);
 }
 if(button(hosting?"Закрыть комнату":"Выйти",x,700,315,2)){cancel();return;}
 if(hosting){
  if(button("Начать игру",x+393,700,382,1)||tap[13])startMatch();
 }else text("Ждём старта от создателя",x+778,741,21,orange,0,1);
 text("Подключиться по коду можно и после старта.",x,805,16,faded);
}
void hudUI(){
 float x=W-256,y=showFPS?67:32;
 rect(x,y,217,43,ink,.87,4);badge(x+15,y+14,18);
 text("В КОМНАТЕ",x+45,y+28,15,snow,0,0,1.2f);text(num(count()),x+169,y+29,20,orange);text("/8",x+187,y+29,18);
 if(!hosting&&!gotState){hintBox("Загрузка города",356);return;}
 for(int i=0;i<8;i++)if(i!=me&&peers[i].here){
  auto& a=peers[i].actor;V p=a.player.p;
  if(showMap){
   float px=38+(p.x+192)*179/384,py=680+(p.z+192)*179/384;
   rect(px-4,py-4,8,8,ink);rect(px-3,py-3,6,6,colors[i]);
  }
  V d=p+up*(4.4f-1.42f*a.player.crouch)-eye;
  float z=-dot(d,view.z);if(z<1.6f||z>145)continue;
  float f=450/tan(lens*.5);
  float xx=W*.5f+dot(d,view.x)*f/z,yy=450-dot(d,view.y)*f/z;
  if(xx<65||xx>W-65||yy<40||yy>840)continue;
  float w=width(peers[i].name,16)+26;
  rect(xx-w/2,yy-22,w,29,ink,.82);text(peers[i].name,xx,yy,16,colors[i],0,.5f);
  point3(xx-5,yy+9,xx+5,yy+9,xx,yy+15,colors[i]);
 }
}
}
