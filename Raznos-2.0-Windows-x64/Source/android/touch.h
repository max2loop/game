#pragma once
namespace Touch {
struct Finger {int action;float x,y,startX,startY;};
Finger fingers[32];
enum {STICK=300,LOOK,UI};
float sx,sy;
struct Pos {float x,y;};
struct Layout {Pos p[22];};
Layout current,draft;
struct Box {float x,y,w,h;};
Box boxAt[22];
bool editing,failed;
int page,drag=-1,finger=-1,under=-1;
float dx,dy;
Pos old;
char fileName[1024];
void load(const char* root){
 snprintf(fileName,sizeof fileName,"%s/layout1.bin",root);
 FILE* f=fopen(fileName,"rb");if(!f)return;
 Layout temp;bool ok=fread(&temp,sizeof temp,1,f)==1;fclose(f);
 if(!ok)return;
 for(auto p:temp.p)if(!(p.x>=0&&p.x<=1&&p.y>=0&&p.y<=900))return;
 current=temp;
}
bool writeLayout(){
 char tmp[1030];snprintf(tmp,sizeof tmp,"%s.tmp",fileName);
 FILE* f=fopen(tmp,"wb");if(!f)return false;
 bool ok=fwrite(&draft,sizeof draft,1,f)==1;
 if(fclose(f)||!ok||rename(tmp,fileName)){remove(tmp);return false;}
 current=draft;return true;
}
Box place(int id,float x,float y,float w,float h){
 auto p=(editing?draft:current).p[id];
 if(p.x>0){x=p.x*W-w/2;y=p.y-h/2;}
 return boxAt[id]={cut(x,8,W-w-8),cut(y,8,892-h),w,h};
}
Box stick(){return place(21,144,474,236,236);}
void clear(){
 drag=finger=-1;
 for(auto& f:fingers)f={};
 memset(held,0,sizeof(held));memset(tap,0,sizeof(tap));mdx=mdy=sx=sy=0;
}
void captureState(bool enabled){locked=enabled;clear();}
bool hit(float x,float y,float a,float b,float w,float h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
int buttons(float x,float y,bool paint){
 int key=0;float c=W*.5f;
 if(editing){under=-1;memset(boxAt,0,sizeof boxAt);}
 auto item=[&](int id,int k,const char* s,float a,float b,float w,float h,U accent=0xffffff,bool high=false){
  auto r=place(id,a,b,w,h);a=r.x;b=r.y;
  if(hit(x,y,a,b,w,h)){key=k;under=id;}
  if(editing){high=id==drag;if(high)accent=orange;}
  if(!paint)return;
  bool lit=(!editing&&held[k])||high;
  rect(a,b,w,h,lit?accent:ink,lit?.92f:.72f,4);
  rect(a,b+h-4,w,4,accent,.9,1);
  text(s,a+w*.5f,b+h*.5f+7,20,lit?ink:snow,0,.5f);
 };
 item(0,27,"Пауза",c-332,28,138,63);
 if(editing||Net::playing)item(1,9,"Счёт",c+194,28,130,63);
 if(!editing&&(Net::playing?Net::dead():!soloHP))return key;
 auto& kit=Shop::local();
 if(editing?page==2:kit.buy>0){

  item(2,'B',"Магазин",W-271,480,214,99,orange,true);
  return key;
 }
 if(editing?page==1:driving>=0){
  item(3,'E',"Выйти",W-269,460,199,82,orange);
  item(4,32,"Тормоз",W-269,580,199,114,orange);
  return key;
 }
 item(5,1,"Огонь",W-230,459,175,134,orange,true);
 if(leftFire)item(6,1,"Огонь",60,359,166,89,orange);
 item(7,2,"Прицел",W-389,479,136,97);
 item(8,'R',"Зарядить",W-228,353,167,84);
 item(9,'C',"Присесть",W-394,616,154,91);
 item(10,32,"Прыжок",W-219,616,157,91);
 if(editing||nearCar>=0)item(11,'E',"Машина",W-413,353,162,85,orange);
 if(editing||(Net::playing&&Net::roundMode()&&Net::eligible(Net::me)))
  item(12,'F',"Точка",W-402,233,193,96,orange,true);
 const char* labels[]={"Пистолет","Автомат","РПГ","Нож"};
 for(int i=0;i<4;i++){
  float a=c-269+136*i;
  if(editing||kit.owns(i))item(13+i,'1'+i,labels[i],a,779,128,80,orange,weapon==i);
  if(editing||kit.owns(i+4)){
   const char* names[]={"Оскол.","Флешка","Молотов","Дым"};
   item(17+i,'5'+i,names[i],a,684,128,74,grenadeColor[i]);
  }
 }
 return key;
}
void begin(){clear();editing=true;draft=current;failed=false;page=0;}
void cancel(){editing=false;clear();}
bool intersects(Box a,Box b){
 return a.w&&b.w&&a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y;
}
Box toolbar(){return {W/2-566,111,1132,94};}
void arrange(int action,int id,float x,float y){
 if(action==3){if(drag>=0)draft.p[drag]=old;clear();return;}
 if(action==0&&drag<0){
  Box bar=toolbar();
  if(hit(x,y,bar.x,bar.y,bar.w,bar.h)){mxUI=x;myUI=y;tap[1]=true;return;}
  buttons(x,y,false);
  if(under<0&&page!=2){auto r=stick();if(hit(x,y,r.x,r.y,r.w,r.h))under=21;}
  if(under<0)return;
  drag=under;finger=id;old=draft.p[drag];
  auto r=boxAt[drag];dx=r.x+r.w/2-x;dy=r.y+r.h/2-y;
 }else if(drag>=0&&id==finger){
  auto r=boxAt[drag];
  draft.p[drag]={cut(x+dx,8+r.w/2,W-8-r.w/2)/W,cut(y+dy,8+r.h/2,892-r.h/2)};
  if(action==1){
   int prev=page;
   for(int i=0;i<3;i++){
    page=i;buttons(-1,-1,false);if(i!=2)stick();
    auto moved=boxAt[drag];
    if(intersects(moved,toolbar()))draft.p[drag]=old;
    for(int j=0;j<22;j++)if(j!=drag&&intersects(moved,boxAt[j]))draft.p[drag]=old;
   }
   page=prev;drag=finger=-1;
  }
 }
}
void event(int action,int id,float x,float y){
 if(editing&&mode==HOW){arrange(action,id,x,y);return;}
 if(action==3){clear();return;}
 if(U(id)>=32)return;
 Finger& f=fingers[id];
 if(action==0){
  int key=UI;
  if(mode==PLAY&&!shopping){
   key=buttons(x,y,false);
   if(!key){
    auto r=stick();
    key=(current.p[21].x?hit(x,y,r.x-22,r.y-22,r.w+44,r.h+44):(x<W*.36f&&y>430))?STICK:LOOK;
   }
  }
  f={key,x,y,x,y};
  if(key==UI){mxUI=x;myUI=y;tap[1]=held[1]=true;}
  else if(key<256){tap[key]=held[key]=true;}
  return;
 }
 if(!f.action)return;
 if(action==1){
  int key=f.action;f={};
  if(key==STICK){sx=sy=0;for(int k=0;k<256;k++)if(k=='W'||k=='A'||k=='S'||k=='D'||k==16)held[k]=false;}
  if(key==UI)key=1;
  if(key<256){held[key]=false;for(auto& t:fingers)if(t.action==key)held[key]=true;}
  return;
 }
 if(f.action==UI){mxUI=x;myUI=y;}
 if(f.action==LOOK||f.action==1||f.action==2){mdx+=(x-f.x)*1.25f;mdy+=(y-f.y)*1.25f;}
 if(f.action==STICK){
  float dx=x-f.startX,dy=y-f.startY,r=root(dx*dx+dy*dy);
  sx=dx/mx(1,r/95);sy=dy/mx(1,r/95);
  held['W']=sy< -24;held['S']=sy>24;held['A']=sx< -24;held['D']=sx>24;held[16]=r>105;
 }
 f.x=x;f.y=y;
}
void disc(float x,float y,float r,U color,float opacity){
 for(int i=0;i<28;i++){
  float a=TAU*i/28,b=TAU*(i+1)/28;
  auto m=uv(x,y,color,opacity);
  quad(m,uv(x+r*cs(a),y+r*sn(a),color,opacity),uv(x+r*cs(b),y+r*sn(b),color,opacity),m);
 }
}
void editor(){
 rect(0,0,W,900,ink,.68f);
 buttons(-1,-1,true);
 if(page!=2){
  auto r=stick();disc(r.x+118,r.y+118,118,drag==21?orange:ink,.85f);
  disc(r.x+118,r.y+118,51,0xd1e4eb,.66f);
 }
 auto bar=toolbar();float x=bar.x+10;
 rect(bar.x,bar.y,bar.w,bar.h,ink,.98f);
 const char* tabs[]={"Бой","Машина","Закупка"};
 for(int i=0;i<3;i++)if(button(tabs[i],x+i*165,123,159,page==i?1:0))page=i;
 if(button("Назад",x+503,123,146))cancel();
 if(button("Сбросить",x+652,123,207,2)){draft={};failed=false;}
 if(button("Сохранить",x+870,123,241,1)){if(writeLayout())cancel();else failed=true;}
 if(drag<0)text(failed?"Ошибка сохранения":"Перетащи на свободное место",W/2,402,23,snow,0,.5f);
}
}
void mobileHud(){
 if(mode!=PLAY||shopping)return;
 Touch::buttons(-1,-1,true);
 if(Shop::local().buy<=0&&!(Net::playing?Net::dead():!soloHP)){
  auto r=Touch::stick();float x=r.x+118,y=r.y+118;
  Touch::disc(x,y,118,ink,.45f);
  Touch::disc(x+Touch::sx,y+Touch::sy,51,0xd1e4eb,.66f);
  rect(x-12,y-102,24,5,orange);
 }
}
