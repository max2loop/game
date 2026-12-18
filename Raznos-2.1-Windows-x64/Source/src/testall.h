#include "ui.h"
void shot(const char* name){stepFrame(.016f);save(name);}
int main(){
 initEGL();startRender();initUI();reset(false);soloKit.buy=0;
 for(auto& t:targets)printf("Target %.1f %.1f %X\n",t.p.x,t.p.z,at(t.p));
 shot("build/menu.ppm");mode=PLAY;swapAnim=0;
 shot("build/auto.ppm");weapon=0;shot("build/gun.ppm");
 weapon=2;shot("build/rpg.ppm");pl.yaw=.59;pl.pitch=.21;
 for(int i=0;i<55;i++){tap[1]=i==0;update(1.f/60);}
 shot("build/damage.ppm");
 printf("destroyed = %d, clusters = %d\n",score,clusterCursor);
 mode=HOW;Bind::begin();shot("build/how.ppm");mode=PLAY;
 reset(true);soloKit.buy=0;tap['E']=true;shot("build/drive.ppm");

 reset(false);soloKit.buy=0;mode=PLAY;swapAnim=hint=0;
 held[17]=true;for(int i=0;i<30;i++)update(1.f/120);
 shot("build/crouch.ppm");held[17]=false;
 reset(false);soloKit.buy=0;swapAnim=hint=0;carN=peopleN=0;
 pl.p={30.8f,2,27.8f};pl.yaw=-.88;pl.pitch=.15f;
 shot("build/stairs.ppm");
 pl.p={22.6f,2,-28.3f};pl.yaw=PI/2-.078f;pl.pitch=.32f;
 shot("build/platform.ppm");
 pl.p={-3,1,7};pl.yaw=.28;pl.pitch=-.24f;peopleN=1;
 people[0]={{0,1,-2},PI,0,0,2,0xdf9141};knockDown(0,xyz(.92f,0,-.22f));
 for(int i=0;i<30;i++)update(1.f/120);
 shot("build/falling.ppm");
 for(int i=0;i<46;i++)update(1.f/120);
 shot("build/ground.ppm");
}
