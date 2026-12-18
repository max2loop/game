#pragma once
#ifdef MOBILE
namespace Touch {extern bool editing;void editor();void begin();void cancel();}
const char* prompt(int,const char* s){return s;}
#else
#ifdef WIN
extern "C" int RegGetValueW(void*,const wchar_t*,const wchar_t*,U,U*,void*,U*);
extern "C" int RegSetKeyValueW(void*,const wchar_t*,const wchar_t*,U,const void*,U);
#endif
namespace Bind {
const int actions[]={'W','S','A','D',32,16,17,'C','E','F','B',9,'M',1,2,'R','1','2','3','4','5','6','7','8'};
const char* labels[]={"Вперёд","Назад","Влево","Вправо","Прыжок / тормоз","Бег","Присесть","Присесть 2","Машина","Действие на точке","Магазин","Счёт","Мини-карта","Огонь","Прицел","Перезарядка","Пистолет","Автомат","РПГ","Нож","Осколочная","Световая","Зажигательная","Дымовая"};
constexpr int count=sizeof(actions)/sizeof(int);
B saved[count],draft[count],down[256];
int waiting=-1;
bool failed;
const char* name(int k){
 static char single[256][2];
 if((k>=48&&k<=57)||(k>=65&&k<=90)){single[k][0]=k;return single[k];}
 switch(k){
 case 1:return "ЛКМ";case 2:return "ПКМ";case 4:return "СКМ";case 5:return "Mouse 4";case 6:return "Mouse 5";
 case 9:return "Tab";case 16:return "Shift";case 17:return "Ctrl";case 32:return "Пробел";
 case 37:return "Left";case 38:return "Up";case 39:return "Right";case 40:return "Down";
 case 8:return "Backspace";case 20:return "Caps Lock";case 45:return "Insert";case 46:return "Delete";
 }
 if(k>=96&&k<=105){static const char* pad[]={"Num 0","Num 1","Num 2","Num 3","Num 4","Num 5","Num 6","Num 7","Num 8","Num 9"};return pad[k-96];}
 if(k>=112&&k<=121){static const char* fn[]={"F1","F2","F3","F4","F5","F6","F7","F8","F9","F10"};return fn[k-112];}
 return nullptr;
}
void defaults(){for(int i=0;i<count;i++)draft[i]=actions[i];}
#ifdef WIN
void* const user=(void*)0xffffffff80000001ULL;
const wchar_t path[]=L"Software\\Raznos";
#endif
void load(){
 defaults();memcpy(saved,draft,count);
#ifdef WIN
 U preference=0,size=4;
 if(!RegGetValueW(user,path,L"AimToggle",16,nullptr,&preference,&size))toggleAim=preference==1;
 U n=count;
 if(RegGetValueW(user,path,L"Keys1",8,nullptr,draft,&n)||n!=count)return;
 bool used[256]={};
 for(B k:draft){if(!name(k)||used[k])return;used[k]=true;}
 memcpy(saved,draft,count);
#endif
}
void begin(){if(!saved[0])load();memcpy(draft,saved,count);waiting=-1;failed=false;}
bool save(){
#ifdef WIN
 if(RegSetKeyValueW(user,path,L"Keys1",3,draft,count))return false;
#endif
 memcpy(saved,draft,count);return true;
}
int physical(int action){
 for(int i=0;i<count;i++)if(actions[i]==action&&saved[i])return saved[i];
 return action;
}
int logical(int k){
 if(mode!=PLAY||!saved[0])return k;
 if(shopping){
  if(k<=6||(k>=49&&k<=56)||k==27)return k;
  return physical('B')==k?'B':0;
 }
 for(int i=0;i<count;i++)if(saved[i]==k)return actions[i];
 for(int a:actions)if(a==k)return 0;
 return k;
}
void input(int k,bool state){
 if(k<=0||k>255)return;
 if(!state){held[down[k]]=false;down[k]=0;return;}
 if(down[k])return;
 if(mode==HOW&&waiting>=0){
  if(k==27)waiting=-1;
  else if(name(k)){
   for(int i=0;i<count;i++)if(draft[i]==k){draft[i]=draft[waiting];break;}
   draft[waiting]=k;waiting=-1;
  }
  return;
 }
 int a=logical(k);if(!a)return;
 down[k]=a;tap[a]=true;held[a]=true;
}
void editor(){
 float x=W*.5f-498;
 rect(0,0,W,H,ink,.75);rect(x-40,26,1076,848,0x101b23,.98);
 badge(x,59,25);text("УПРАВЛЕНИЕ",x+46,88,45,snow,1);
 text(waiting>=0?"Нажми клавишу или кнопку мыши. Esc отменяет выбор.":"Выбери действие. Если клавиша занята, действия поменяются местами.",x,131,20,orange);
 for(int i=0;i<count;i++){
  float a=x+(i/12)*510,b=152+i%12*47;
  bool hot=over(a,b,486,43);
  rect(a,b,486,43,i==waiting?orange:hot?0x395060:0x20303c);
  text(labels[i],a+14,b+29,20,i==waiting?ink:snow);
  text(i==waiting?"...":name(draft[i]),a+470,b+29,20,i==waiting?ink:orange,0,1);
  if(hot&&click){click=false;waiting=i;play(CLICK);}
 }
 text(failed?"Не удалось сохранить настройки":"Esc   Пауза       F11   Полный экран       Колесо мыши   Смена оружия",x,747,18,faded);
 if(button("Назад",x,772,210,2)){waiting=-1;mode=backTo;}
 if(button("Сбросить",x+360,772,240,2)){defaults();waiting=-1;}
 if(button("Сохранить",x+726,772,270,1)){waiting=-1;if(save())mode=backTo;else failed=true;}
}
}
const char* prompt(int k,const char* s){
 static char lines[8][180];static int slot;
 char* a=lines[slot++%8];int i=0;
 const char* p=Bind::name(Bind::physical(k));
 while(p&&*p)a[i++]=*p++;
 a[i++]=' ';a[i++]=' ';
 while(*s&&i<179)a[i++]=*s++;
 a[i]=0;return a;
}
#endif
