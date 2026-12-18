// Local opponents use the same movement, reload, hit checks and timers as human players.
struct Mind{V goal,next,last,cover;float path,wait,focus,memory,hide,think;int target;};
Mind minds[NPLAY];
constexpr int grid=112;
V route(V from,V goal){
 static int prev[grid*grid],queue[grid*grid];
 static B floorHeight[grid*grid];
 constexpr int half=grid/2;
 int y=rooftop?DECK:1;
 auto idx=[&](V v){return int(cut(fl(v.x)+half,1,grid-2))+grid*int(cut(fl(v.z)+half,1,grid-2));};
 auto point=[&](int n){return xyz(n%grid-half+.5f,floorHeight[n],n/grid-half+.5f);};
 int start=idx(from),end=idx(goal),tail=1,best=start;
 memset(prev,-1,sizeof(prev));prev[start]=start;queue[0]=start;floorHeight[start]=int(from.y+.15f);
 float near=(flat(from-goal)).len2();
 const int delta[]={-1,1,grid,-grid};
 for(int h=0;h<tail&&best!=end;h++){
  int a=queue[h];
  for(int d:delta){
   int b=a+d;
   if(b<=grid||b>=grid*(grid-1)||b%grid==0||b%grid==grid-1||prev[b]!=-1)continue;
   int x=b%grid-half,z=b/grid-half;
   if(!get(x,y-1,z))continue;
   int high=y;
   while(high<y+9&&get(x,high,z))high++;
   if(high>floorHeight[a]+1||high<floorHeight[a]-3||get(x,high+1,z)||get(x,high+2,z)||get(x,high+3,z))continue;
   floorHeight[b]=high;prev[b]=a;
   V p=point(b);
   if(!rooftop&&carContact(p)>=0)continue;
   queue[tail++]=b;float dist=flat(goal-p).len2();
   if(dist<near){best=b;near=dist;}
  }
 }
 if(best==start)return goal;
 int k=best;while(prev[k]!=start)k=prev[k];
 int first=k;
 for(int n=best;n!=start;n=prev[n]){
  V d=flat(point(n)-point(start));if((!d.x||!d.z)&&d.len2()<=16&&dot(d,point(first)-point(start))>0){k=n;break;}
 }
 return point(k);
}
bool walkable(V p){
 return at(p-up*.25f)&&!at(p+up*.4f)&&!at(p+up*2.7f)&&carContact(p)<0;
}
V shelter(V from,V threat,int i){
 V best=from;float score=0;
 for(int k=0;k<24;k++){
  V p=from+front((k+i)*TAU/12)*(k<12?4.f:8.f);
  if(!walkable(p))continue;
  V d=p+up*1.7f-threat;
  if(ray(threat,d.unit(),d.len(),false).i<0)continue;
  float rating=20-(p-from).len()+d.len()*.12f;
  if(rating>score){best=p;score=rating;}
 }
 return best;
}
void botKeys(int i,float dt){
 if(equipment().buy>0){
  if(!equipment().owns(AUTO)&&equipment().cash>=prices[AUTO])purchase(AUTO);
  return;
 }
 if(equipment().blind>.2f)return;
 Mind& b=minds[i];b.wait-=dt;b.path-=dt;b.memory-=dt;b.hide-=dt;b.think-=dt;
 auto& u=unit[i];auto& r=match;
 bool task=roundMode()&&(r.carrier==i||(r.armed>=0&&u.team!=r.attacker));
 V eyes=playerEye();int target=-1;float best=110;
 for(int j=0;j<NPLAY;j++)if(peers[j].here&&enemy(i,j)&&unit[j].hp&&!unit[j].shield){
  auto& t=peers[j].actor.player;
  V offset=t.p+up*(2.08f-t.crouch)-eyes;float d=offset.len();
  if(d<best&&!smoked(eyes,eyes+offset)&&ray(eyes,offset.unit(),d).d>=d){target=j;best=d;}
 }
 if(target!=b.target){b.focus=0;b.target=target;}
 if(target>=0){
  b.focus+=dt;b.memory=2.8f;b.last=peers[target].actor.player.p;
  if(!task&&b.think<=0&&(reload>0||u.hp<38||u.hurt>.17f||u.limp>0)){
   b.cover=shelter(pl.p,b.last+up*2.7f,i);b.think=2.6f;
   if((b.cover-pl.p).len2()>1){b.hide=1.38f;b.path=0;}
  }
 }
 if(weapon<2&&reload<=0&&target<0&&ammo[weapon]<mags[weapon]*.5f)tap['R']=true;
 if(task){
  int point=r.armed>=0?r.armed:(rule==DUO?0:(r.wins[0]+r.wins[1])%2);
  b.goal=site(point);
 }else if(roundMode()&&r.armed>=0)b.goal=site(r.armed)+V{(i%2?5.f:-5.f),0,(i%4<2?5.f:-5.f)};
 else if(roundMode()&&r.carrier>=0&&u.team==r.attacker){
  V escort=peers[r.carrier].actor.player.p;
  b.goal=escort+V{escort.x<0?5.f:-5.f,0,escort.z>0?-7.f:7.f};
 }
 else if(roundMode()&&u.team!=r.attacker){
  int point=rule==DUO?0:i%2;
  b.goal=site(point)+V{float((i%3)-1)*4,0,float(i%2?-4:4)};
 }else if(b.wait<=0||flat(b.goal-pl.p).len()<2){
  b.wait=3+rf()*2;
  // Search lanes rather than tracking invisible opponents through walls.
  b.goal=front(gameTime*.35f+i*2.39f)*(8+rf()*24)+up*(rooftop?DECK:1);
 }
 if(!task&&b.memory>0&&r.armed<0)b.goal=b.last;
 if(!task&&b.hide>0)b.goal=b.cover;
 bool flee=false;
 for(auto& g:grenades)if(g.life>0&&(g.type==FIRE||g.type==FRAG)&&flat(g.p-pl.p).len2()<36){
  V escape=pl.p+flat(pl.p-g.p).unit()*6;
  if(walkable(escape)){b.goal=escape;flee=true;break;}
 }
 if(b.path<=0||flat(pl.p-b.next).len2()<.34f){b.next=route(pl.p,b.goal);b.path=.36f+rf()*.12f;}
 V move=flat(b.next-pl.p).unit(),dir=move;
 for(int j=0;j<NPLAY;j++)if(i!=j&&peers[j].here&&unit[j].hp){
  V d=flat(pl.p-peers[j].actor.player.p);
  float distance=d.len();
  if(distance<2.8f)move=(move+d.unit()*(2.8f-distance)*1.25f).unit();
 }
 bool work=task&&eligible(i);
 if(work){held['F']=true;return;}
 if(target>=0){
  auto& m=peers[target].actor.player;
  dir=(m.p+flat(m.v)*mn(.09f,best*.0016f)+up*(2.04f-m.crouch)-eyes).unit();
  if(!task&&!flee&&b.hide<=0&&best<=24){
   V dodge=side(pl.yaw)*(sn(gameTime*2.65f+i)>0?1.f:-1.f);
   move=walkable(pl.p+dodge*2.1f)?dodge:V{};
  }
  if(best>18&&b.focus>.32f)held[2]=true;
 }
 float yaw=atan2(dir.x,-dir.z),pitch=atan2(dir.y,flat(dir).len());
 float err=wrap(yaw-pl.yaw),upErr=pitch-pl.pitch;
 mdx=cut(err,-dt*3.4f,dt*3.4f)/.00205f;
 mdy=-cut(upErr,-dt*2,dt*2)/.00205f;
 if(target>=0&&b.focus>.47f+.06f*i&&ab(err)<.10f&&ab(upErr)<.15f&&sn(gameTime*4.6f+i)>.04f){
  held[1]=true;
  if(fireClock<=0){tap[1]=true;mdx+=rr(18);mdy+=rr(13);}
 }
 if(b.hide>0&&flat(pl.p-b.cover).len2()<2&&!task&&!flee){held[17]=true;return;}
 if(!task&&!flee&&target<0&&b.memory<=0&&roundMode()&&flat(pl.p-b.goal).len2()<4)return;
 if(walkable(pl.p+move*1.8f)||task||target<0||best>24){
  float x=dot(side(pl.yaw),move),z=dot(front(pl.yaw),move);
  held['W']=z>.38f;held['S']=z<-.38f;held['D']=x>.38f;held['A']=x<-.38f;
  if(pl.ground&&flat(pl.v).len()<.6&&b.path<.18f)tap[32]=true;
 }
}
