#define MOBILE
#include <jni.h>
#include <android/log.h>
#include <time.h>
#include "base.h"
static JNIEnv* env;
static jobject activity;
static bool leftFire=true;
void mobileHud();
void mobileEdit(int field,const char* s){
 auto method=env->GetMethodID(env->GetObjectClass(activity),"editField","(ILjava/lang/String;)V");
 env->CallVoidMethod(activity,method,field,env->NewStringUTF(s));
}
void mobileCopy(const char* s){
 auto method=env->GetMethodID(env->GetObjectClass(activity),"copy","(Ljava/lang/String;)V");
 env->CallVoidMethod(activity,method,env->NewStringUTF(s));
}
void mobilePaste(char* s){
 auto method=env->GetMethodID(env->GetObjectClass(activity),"paste","()Ljava/lang/String;");
 auto value=(jstring)env->CallObjectMethod(activity,method);
 auto chars=env->GetStringUTFChars(value,nullptr);
 int n=0;while(chars[n]&&n<96){s[n]=chars[n];n++;}s[n]=0;
 env->ReleaseStringUTFChars(value,chars);
}
#include "ui.h"
#include "touch.h"
void capture(bool b){Touch::captureState(b);}
void fullscreen(){}
struct Failure {};
void fatal(const char* reason){__android_log_print(6,"Raznos","%s",reason);throw Failure{};}
#define ENTRY(ret,name) extern "C" JNIEXPORT ret JNICALL Java_game_raznos_city_Main_##name
static bool started,ready;
static char prefs[1024];
struct Options{int tap,gyro,left;float gain;};
void storeOptions(){
 FILE* f=fopen(prefs,"wb");if(!f)return;
 Options values={toggleAim,gyroEnabled,leftFire,gyroGain};
 fwrite(&values,sizeof values,1,f);fclose(f);
}
ENTRY(void,motion)(JNIEnv*,jobject,jfloat x,jfloat y){tilt(x,y);}
ENTRY(jboolean,tracking)(JNIEnv*,jobject){return gyroEnabled&&gyroAvailable&&mode==PLAY&&!shopping;}
ENTRY(jboolean,init)(JNIEnv* e,jobject,jstring root,jboolean hasGyro){
 auto path=e->GetStringUTFChars(root,nullptr);
 gyroAvailable=hasGyro;snprintf(prefs,sizeof prefs,"%s/controls21.bin",path);
 FILE* f=fopen(prefs,"rb");
 if(f){
  Options o;if(fread(&o,sizeof o,1,f)==1&&o.gain>=.1f&&o.gain<=3){
   toggleAim=o.tap;gyroEnabled=o.gyro&&gyroAvailable;leftFire=o.left;gyroGain=o.gain;
  }fclose(f);
 }
 Touch::load(path);e->ReleaseStringUTFChars(root,path);
 ready=false;
 try{
  memset(chunks,0,sizeof(chunks));memset(dirty,1,sizeof(dirty));
  startRender();initUI();
  if(!started||quit){Net::stop();shadows=false;mode=MENU;quit=false;reset(false);started=true;}
  ready=true;
 }catch(Failure&){}
 return ready;
}
ENTRY(void,resize)(JNIEnv*,jobject,jint w,jint h){sw=w;sh=h;W=900.f*w/h;}
ENTRY(void,touch)(JNIEnv*,jobject,jint a,jint id,jfloat x,jfloat y){if(ready)Touch::event(a,id,x*W,y*900);}
ENTRY(void,back)(JNIEnv*,jobject){if(mode==MENU)quit=true;else tap[27]=true;}
ENTRY(void,suspendGame)(JNIEnv*,jobject){if(ready){storeOptions();Touch::clear();pauseGame();}}
ENTRY(void,setField)(JNIEnv* e,jobject,jint field,jstring value){
 if(mode!=ROOMS||field<1||field>3)return;
 auto s=e->GetStringUTFChars(value,nullptr);Net::field=field;
 (field==1?Net::nickname:field==2?Net::typedCode:Net::serverIP)[0]=0;
 for(int j=0;s[j]&&j<96;j++)Net::addKey(s[j]);e->ReleaseStringUTFChars(value,s);
}
ENTRY(jint,draw)(JNIEnv* e,jobject self,jfloat elapsed,jshortArray sound){
 if(!ready)return 0;
 env=e;activity=self;
 static float total=0;static int frames=0;
 total+=elapsed;frames++;
 if(total>=.5f){fps=int(frames/total+.5f);total=0;frames=0;}
 bool settings=mode==SETTINGS;
 stepFrame(cut(elapsed,.0001f,.1f));
 if(settings&&mode!=SETTINGS)storeOptions();
 activity=nullptr;env=nullptr;
 if(quit){Net::stop();return -1;}
 static short audio[4410];int n=int(cut(elapsed*44100.f,1,4410));
 mixSound(audio,n);e->SetShortArrayRegion(sound,0,n,audio);return n;
}
