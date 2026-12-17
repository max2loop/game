#include "ui.h"
#include <cassert>
void snap(const char* name){stepFrame(.016f);save(name);}
void press(float x,float y){mxUI=x;myUI=y;tap[1]=true;stepFrame(.016f);mxUI=myUI=0;}
int main(){
 initEGL();startRender();initUI();reset(false);
 press(235,390);assert(Net::practice);
 stepFrame(.01f);press(301,372);assert(Net::rule==Net::PLANT&&rooftop);
 snap("build/quick.ppm");press(477,763);assert(mode==PLAY&&Net::count()==4);
 for(int j=0;j<90;j++)Net::tick(.01f);
 snap("build/arena.ppm");
 held[9]=true;snap("build/tab.ppm");held[9]=false;
 auto& a=Net::peers[0].actor;
 a.player.p={-30,DECK,0};a.player.yaw=1.09;a.player.pitch=.12f;
 held['F']=true;
 for(int j=0;j<126;j++)Net::tick(.01f);
 snap("build/plant.ppm");
 for(int j=0;j<130;j++)Net::tick(.01f);
 held['F']=false;
 snap("build/armed.ppm");
 Net::finishRound(0,Net::DETONATED);
 snap("build/round.ppm");
 Net::lobby();press(310,434);assert(Net::rule==Net::DUO);press(341,251);
 assert(rooftop);press(456,760);assert(Net::count()==4);
 Net::damage(0,100,1);snap("build/spec.ppm");
 Net::lobby();press(310,519);assert(Net::rule==Net::DM);press(452,762);
 for(int j=0;j<8;j++)if(Net::peers[j].here){auto p=Net::peers[j].actor.player.p;printf("spawn %d %.1f %.1f %.1f\n",j,p.x,p.y,p.z);}
 for(int j=0;j<175;j++)Net::tick(.01f);
 snap("build/dm.ppm");
 Net::cancel();Net::openMenu();Net::create(0x7f000001,false);Net::admit(1,"HARBOUR");
 press(881,339);press(983,386);assert(Net::rule==Net::DUO&&Net::mapId==1);
 snap("build/duo.ppm");Net::stop();
}
