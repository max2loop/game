#pragma once
namespace Touch {
struct Finger {int action;float x,y,startX,startY;};
Finger fingers[32];
enum {STICK=300,LOOK,UI};
float sx,sy;
struct Pos {float x,y;};
struct Layout {Pos p[22];int scale[22],fade[22];};
int selected=-1;
bool blocked;
float scale(int i);
float opacity(int i);
Layout current,draft;
struct Box {float x,y,w,h;};
Box boxAt[22];
bool editing,failed;
float scale(int i){return 1+(editing?draft:current).scale[i]*.01f;}
float opacity(int i){return 1-(editing?draft:current).fade[i]*.01f;}
int page,drag=-1,finger=-1,under=-1;
float dx,dy;
Pos old;
char fileName[1024];
void load(const char* root){
 snprintf(fileName,sizeof fileName,"%s/layout1.bin",root);
 FILE* f=fopen(fileName,"rb");if(!f)return;
 Layout temp={};size_t n=fread(&temp,1,sizeof temp,f);fclose(f);
 bool ok=n==sizeof temp||n==sizeof temp.p;
 for(int i=0;i<22;i++)if(temp.scale[i]<-40||temp.scale[i]>80||temp.fade[i]<0||temp.fade[i]>80)return;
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
 float factor=scale(id);x+=w*(1-factor)/2;y+=h*(1-factor)/2;w*=factor;h*=factor;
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
  auto r=place(id,a,b,w,h);a=r.x;b=r.y;w=r.w;h=r.h;float alpha=opacity(id);
  if(hit(x,y,a,b,w,h)){key=k;under=id;}
  if(editing){high=id==drag||id==selected;if(high)accent=orange;}
  if(!paint)return;
  bool lit=(!editing&&held[k])||high;
  if(editing&&id==selected)rect(a-4,b-4,w+8,h+8,orange,.66f,4);
  rect(a,b,w,h,lit?accent:ink,(lit?.92f:.72f)*alpha,4);
  rect(a,b+h-4,w,4,accent,.9f*alpha,1);
  text(s,a+w*.5f,b+h*.5f+7*scale(id),20*scale(id),lit?ink:snow,0,.5f,0,alpha);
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
 else if(!editing&&!key){
  if(hit(x,y,0,0,W*.30f,333))key=1;
  if(paint){rect(0,0,W*.30f,333,orange,held[1]?.13f:.035f);rect(0,330,W*.30f,3,orange,.48f);text("Огонь",W*.15f,307,20,orange,0,.5f);}
 }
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
void begin(){clear();editing=true;selected=-1;blocked=false;draft=current;failed=false;page=0;}
void cancel(){editing=false;clear();}
bool intersects(Box a,Box b){
 return a.w&&b.w&&a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y;
}
Box toolbar(){return {W/2-566,111,1132,94};}
Box tools(){return {W/2-300,326,600,170};}
bool validSpot(int id){
 int prev=page;bool valid=true;
 for(int i=0;i<3;i++){
  page=i;buttons(-1,-1,false);if(i!=2)stick();
  auto moved=boxAt[id];
  if(intersects(moved,toolbar()))valid=false;
  for(int j=0;j<22;j++)if(j!=id&&intersects(moved,boxAt[j]))valid=false;
 }
 page=prev;buttons(-1,-1,false);if(page!=2)stick();
 return valid;
}
void resizeButton(int delta){
 int i=selected,was=draft.scale[i];auto r=boxAt[i];Pos before=draft.p[i];
 draft.scale[i]=int(cut(was+delta,-40,80));
 blocked=false;
 if(validSpot(i))return;
 for(int ring=1;ring<=18;ring++)for(int k=0;k<16;k++){
  V d=front(TAU*k/16)*(ring*8);
  draft.p[i]={cut((r.x+r.w/2+d.x)/W,.001f,1),cut(r.y+r.h/2+d.z,0,900)};
  if(validSpot(i))return;
 }
 draft.scale[i]=was;draft.p[i]=before;blocked=true;
}
void arrange(int action,int id,float x,float y){
 if(action==3){if(drag>=0)draft.p[drag]=old;clear();return;}
 if(action==0&&drag<0){
  Box bar=toolbar(),t=tools();
  if(selected>=0&&hit(x,y,t.x,t.y,t.w,t.h)){mxUI=x;myUI=y;tap[1]=true;return;}
  if(hit(x,y,bar.x,bar.y,bar.w,bar.h)){mxUI=x;myUI=y;tap[1]=true;return;}
  buttons(x,y,false);
  if(under<0&&page!=2){auto r=stick();if(hit(x,y,r.x,r.y,r.w,r.h))under=21;}
  blocked=false;
  if(under<0){selected=-1;return;}
  selected=under;
  drag=under;finger=id;old=draft.p[drag];
  auto r=boxAt[drag];dx=r.x+r.w/2-x;dy=r.y+r.h/2-y;
 }else if(drag>=0&&id==finger){
  auto r=boxAt[drag];
  draft.p[drag]={cut(x+dx,8+r.w/2,W-8-r.w/2)/W,cut(y+dy,8+r.h/2,892-r.h/2)};
  if(action==1){
   if(!validSpot(drag)){draft.p[drag]=old;blocked=true;}
   drag=finger=-1;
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
  sx=dx/mx(1,r/(95*scale(21)));sy=dy/mx(1,r/(95*scale(21)));
  float gain=scale(21);sx/=gain;sy/=gain;
  held['W']=sy< -24;held['S']=sy>24;held['A']=sx< -24;held['D']=sx>24;held[16]=r>105*gain;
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
  auto r=stick();float cx=r.x+r.w/2,cy=r.y+r.h/2;
  disc(cx,cy,r.w/2,selected==21?orange:ink,.85f*opacity(21));
  disc(cx,cy,51*scale(21),0xd1e4eb,.66f*opacity(21));
 }
 auto bar=toolbar();float x=bar.x+10;
 rect(bar.x,bar.y,bar.w,bar.h,ink,.98f);
 const char* tabs[]={"Бой","Машина","Закупка"};
 for(int i=0;i<3;i++)if(button(tabs[i],x+i*165,123,159,page==i?1:0)) {page=i;selected=-1;blocked=false;}
 if(button("Назад",x+503,123,146))cancel();
 if(button("Сбросить",x+652,123,207,2)){draft={};selected=-1;failed=blocked=false;}
 if(button("Сохранить",x+870,123,241,1)){if(writeLayout())cancel();else failed=true;}
 if(drag<0&&selected>=0){
  Box t=tools();rect(t.x,t.y,t.w,t.h,ink,.97f);
  for(int i=0;i<2;i++){
   float y=t.y+9+i*77;
   text(i?"Прозрачность":"Размер",t.x+18,y+44,22);
   int n=i?draft.fade[selected]:100+draft.scale[selected];
   text(num(n),t.x+282,y+46,27,orange,0,1);
   text("%",t.x+287,y+45,20,orange);
   for(int k=0;k<2;k++){
    float a=t.x+335+119*k;
    bool hot=over(a,y,108,66);rect(a,y,108,66,hot?orange:0x344452);
    rect(a+39,y+31,30,4,snow);if(k)rect(a+52,y+18,4,30,snow);
    if(hot&&click){
     click=false;int delta=k?10:-10;
     if(i)draft.fade[selected]=int(cut(n+delta,0,80));else resizeButton(delta);
    }
   }
  }
  text(blocked?"Нет места. Передвинь кнопку":"Коснись пустого места, чтобы закрыть",W/2,528,19,blocked?orange:snow,0,.5f);
 }else if(drag<0)text(failed?"Ошибка сохранения":"Коснись кнопки или перетащи её",W/2,402,23,snow,0,.5f);
}
}
void mobileHud(){
 if(mode!=PLAY||shopping)return;
 Touch::buttons(-1,-1,true);
 if(Shop::local().buy<=0&&!(Net::playing?Net::dead():!soloHP)){
  auto r=Touch::stick();float x=r.x+r.w/2,y=r.y+r.h/2,g=Touch::scale(21),a=Touch::opacity(21);
  Touch::disc(x,y,118*g,ink,.45f*a);
  Touch::disc(x+Touch::sx*g,y+Touch::sy*g,51*g,0xd1e4eb,.66f*a);
  rect(x-12*g,y-102*g,24*g,5*g,orange,a);
 }
}
