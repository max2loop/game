#include "ui.h"
#include <cassert>
void shotUI(const char* name){stepFrame(.016f);save(name);}
void pressUI(float x,float y){mxUI=x;myUI=y;tap[1]=true;stepFrame(.016f);mxUI=myUI=0;}
int main(){
 initEGL();startRender();initUI();reset(false);
 shotUI("build/online-menu.ppm");pressUI(235,478);assert(mode==ROOMS);
 Net::localChoice=Net::addressCount-1;Net::typing('M');Net::typing('A');Net::typing('X');shotUI("build/create.ppm");
 pressUI(760,234);shotUI("build/through.ppm");pressUI(508,229);pressUI(987,741);
 assert(mode==LOBBY_SCREEN);pressUI(1055,258);assert(Net::copied);
 shotUI("build/room.ppm");Net::cancel();Net::openMenu();pressUI(1093,239);pressUI(1039,482);
 U ip;bool via;Net::Key k;assert(Net::decode(Net::typedCode,ip,k,via));shotUI("build/code.ppm");
 Net::create(0x7f000001,false);Net::admit(1,"HARBOUR");Net::admit(2,"ALEX");Net::admit(3,"FROST");Net::admit(5,"START");
 shotUI("build/friends.ppm");pressUI(1003,732);assert(mode==PLAY&&Net::playing);
 pl.p={0,1,25};pl.pitch=.045f;pl.yaw=0;Net::peers[0].actor.save();swapAnim=0;
 Net::peers[1].actor.player.yaw=2.3f;Net::peers[2].actor.player.p.z=7;
 for(int i=0;i<60;i++)Net::tick(.01f);
 shotUI("build/coop.ppm");tap[27]=true;shotUI("build/pause12.ppm");
 pressUI(805,405);assert(mode==LOBBY_SCREEN);
 pressUI(540,729);assert(mode==MENU&&!Net::session);
}
