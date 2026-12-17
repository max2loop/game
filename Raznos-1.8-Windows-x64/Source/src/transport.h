#pragma once
#include "base.h"
// The same framed, little-endian protocol is used for direct and relayed rooms.
namespace Net {
using Key=unsigned long long;
constexpr int PORT=38642,NPLAY=10,MAXDATA=16384,CAP=524288;
constexpr U MAGIC=0x38315a52;
enum Kind{CREATE=1,JOIN,READY,WELCOME,ARRIVE,LEFT,ERRORMSG,PULSE,ROSTER,START,STATE,INPUT,BLOCKS,LOBBY,EVENT,TEAM};
struct Packet{
 B b[MAXDATA];int n,pos;bool bad;
 void init(){n=pos=0;bad=false;}
 void w(int v){if(n<MAXDATA)b[n++]=B(v);else bad=true;}
 void w2(int v){w(v);w(U(v)>>8);}
 void w4(U v){w2(v);w2(v>>16);}
 void w8(Key v){w4(v);w4(v>>32);}
 int r(){if(pos>=n){bad=true;return 0;}return b[pos++];}
 int r2(){int a=r();return a|(r()<<8);}
 U r4(){U a=r2();return a|(U(r2())<<16);}
 Key r8(){Key a=r4();return a|(Key(r4())<<32);}
 bool good(){return !bad&&pos==n;}
 void writeName(const char* s){for(int i=0;i<12;i++)w(s[i]);}
 void readName(char* s){
  bool ended=false;
  for(int i=0;i<12;i++){int v=r();if(!v)ended=true;
   s[i]=ended?0:((v>='A'&&v<='Z')||(v>='0'&&v<='9')||v=='-'||v=='_'?v:'_');}
  s[12]=0;
 }
};
Packet msg,rx;
U addresses[24];int addressCount;
void addAddress(U ip){
 if(!ip||(ip>>24)==127||(ip>>24)==0||(ip>>24)>=224||(ip>>16)==0xa9fe||addressCount>=23)return;
 for(int i=0;i<addressCount;i++)if(addresses[i]==ip)return;
 addresses[addressCount++]=ip;
}
}
#ifdef WIN
namespace Net{
struct sockaddr;using Sock=Size;
constexpr Sock invalid=~Sock(0);
struct Addr{unsigned short family,port;U ip;B extra[8];};
extern "C" {
 int WSAStartup(unsigned short,void*);int WSAGetLastError();
 Sock socket(int,int,int);int connect(Sock,const struct sockaddr*,int);int bind(Sock,const struct sockaddr*,int);
 int listen(Sock,int);Sock accept(Sock,Addr*,int*);int closesocket(Sock);
 int ioctlsocket(Sock,U,U*);int setsockopt(Sock,int,int,const void*,int);
 int send(Sock,const void*,int,int);int recv(Sock,void*,int,int);
 U GetIpAddrTable(void*,U*,int);
 int BCryptGenRandom(void*,B*,U,U);
}
bool readyNet(){static bool ok;static Size data[72];if(!ok)ok=WSAStartup(0x0202,data)==0;return ok;}
void detect(){
 static U table[8192];U size=sizeof(table);addressCount=0;
 if(GetIpAddrTable(table,&size,0)==0)for(U i=0;i<table[0]&&i<1365;i++)if(!(table[6+i*6]&(0x48u<<16)))addAddress(__builtin_bswap32(table[1+i*6]));
 addresses[addressCount++]=0x7f000001u;
}
Key randomKey(){Key x=0;return BCryptGenRandom(nullptr,(B*)&x,8,2)?0:x;}
bool again(bool pending=false){int e=WSAGetLastError();return e==10035||e==10036||e==10037||(pending&&e==10057);}
void closeFd(Sock s){closesocket(s);}
bool tune(Sock s){U yes=1;setsockopt(s,6,1,&yes,4);return ioctlsocket(s,0x8004667e,&yes)==0;}
Addr endpoint(U ip){return {2,__builtin_bswap16(PORT),__builtin_bswap32(ip),{}};}
int writeFd(Sock s,const B* p,int n){return send(s,p,n,0);}
}
#else
#include <sys/socket.h>
#include <sys/random.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <ifaddrs.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
namespace Net{
using Sock=int;using Addr=sockaddr_in;constexpr Sock invalid=-1;
bool readyNet(){return true;}
void detect(){
 addressCount=0;ifaddrs* list=nullptr;
 if(getifaddrs(&list)==0){
  for(ifaddrs* a=list;a;a=a->ifa_next)if(a->ifa_addr&&a->ifa_addr->sa_family==AF_INET)
   addAddress(ntohl(((sockaddr_in*)a->ifa_addr)->sin_addr.s_addr));
  freeifaddrs(list);
 }
 addresses[addressCount++]=0x7f000001u;
}
Key randomKey(){Key x=0;return getrandom(&x,8,0)==8?x:0;}
bool again(bool pending=false){return errno==EAGAIN||errno==EINTR||errno==EINPROGRESS||(pending&&errno==ENOTCONN);}
void closeFd(Sock s){::close(s);}
bool tune(Sock s){int yes=1;setsockopt(s,IPPROTO_TCP,TCP_NODELAY,&yes,4);return fcntl(s,F_SETFL,O_NONBLOCK)==0;}
Addr endpoint(U ip){return {AF_INET,htons(PORT),{htonl(ip)},{}};}
int writeFd(Sock s,const B* p,int n){return send(s,p,n,MSG_NOSIGNAL);}
}
#endif
namespace Net{
Sock openSocket(U ip,bool host){
 Sock s=socket(2,1,6);if(s==invalid)return s;
 Addr a=endpoint(ip);
 if(tune(s)){
  if(host){
#ifdef WIN
   U exclusive=1;setsockopt(s,0xffff,-5,&exclusive,4);
#else
   int reuse=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&reuse,4);
#endif
   if(!bind(s,(const sockaddr*)&a,sizeof(a))&&!listen(s,12))return s;
  }else if(!connect(s,(const sockaddr*)&a,sizeof(a))||again(true))return s;
 }
 closeFd(s);return invalid;
}
struct Link{
 Sock fd;bool live,failed,verified,sent;
 B out[CAP],in[32768];int start,end,got;float idle;
 void close(){if(live)closeFd(fd);live=false;failed=verified=sent=false;got=start=end=0;idle=0;}
 void attach(Sock s){close();fd=s;live=true;}
 int queued()const{return end-start;}
 void frame(int kind,int slot,const Packet& p){
  if(!live||failed)return;
  if(p.bad||p.n+4>CAP-queued()){failed=true;return;}
  if(end+p.n+4>CAP){int n=queued();for(int i=0;i<n;i++)out[i]=out[i+start];start=0;end=n;}
  out[end++]=B(p.n);out[end++]=B(p.n>>8);out[end++]=B(kind);out[end++]=B(slot);
  for(int j=0;j<p.n;j++)out[end++]=p.b[j];
 }
 void flush(){
  if(!live||failed)return;
  while(start<end){
   int r=writeFd(fd,out+start,end-start);
   if(r<0&&again(!sent))return;
   if(r<=0){failed=true;return;}
   start+=r;sent=true;
  }
  start=end=0;
 }
 bool next(int& kind,int& slot,Packet& p){
  if(!live||failed||!sent&&!verified&&queued())return false;
  while(true){
   if(got>=4){
    int len=in[0]+256*in[1];
    if(len>MAXDATA){failed=true;return false;}
    if(got>=len+4){
     kind=in[2];slot=in[3];p.init();p.n=len;
     for(int j=0;j<len;j++)p.b[j]=in[j+4];
     got-=len+4;for(int j=0;j<got;j++)in[j]=in[j+len+4];
     idle=0;return true;
    }
   }
   int r=recv(fd,in+got,sizeof(in)-got,0);
   if(r<0&&again(!sent))return false;
   if(r<=0){failed=true;return false;}
   got+=r;
  }
 }
};
constexpr char digits[]="0123456789ABCDEFGHJKMNPQRSTVWXYZ";
int digit(int c){
 if(c=='I'||c=='L')c='1';if(c=='O')c='0';
 for(int j=0;j<32;j++)if(digits[j]==c)return j;return -1;
}
int strsize(const char* s){int n=0;while(s[n])n++;return n;}
void copyStr(char* d,const char* s,int cap){int i=0;while(i<cap&&s[i]){d[i]=s[i];i++;}while(i<=cap)d[i++]=0;}
void ipText(U ip,char* out){
 int n=0;for(int i=3;i>=0;i--){
  int b=(ip>>(8*i))&255;if(b>99)out[n++]='0'+b/100;
  if(b>9)out[n++]='0'+(b/10)%10;out[n++]='0'+b%10;if(i)out[n++]='.';
 }out[n]=0;
}
U parseIP(const char* s){
 U ip=0;
 for(int i=0;i<4;i++){
  int x=0,k=0;while(*s>='0'&&*s<='9'){x=x*10+*s++-'0';if(++k>3)return 0;}
  if(k==0||x>255||(i==3?*s!=0:*s++!='.'))return 0;
  ip=ip*256+x;
 }
 return (ip>>24)>0&&(ip>>24)<224?ip:0;
}
// 80 bits: IPv4, a fresh 40-bit room secret, relay bit and a transcription check.
int check(U ip,Key key,bool relay){return (hash(ip^U(key)^U(key>>32)^(relay?12341u:13097u))&127)+128*relay;}
void makeCode(char* dst,U ip,Key key,bool relay){
 Key hi=(Key(ip)<<8)|check(ip,key,relay);
 for(int j=0;j<8;j++){dst[j]=digits[(hi>>(35-5*j))&31];dst[8+j]=digits[(key>>(35-5*j))&31];}dst[16]=0;
}
bool decode(const char* s,U& ip,Key& key,bool& relay){
 Key hi=0;key=0;
 if(strsize(s)!=16)return false;
 for(int i=0;i<16;i++){int d=digit(s[i]);if(d<0)return false;if(i<8)hi=hi*32+d;else key=key*32+d;}
 ip=U(hi>>8);relay=(hi&128)!=0;
 return key&&ip>>24&&(ip>>24)<224&&check(ip,key,relay)==(hi&255);
}
void groups(const char* src,char* dst){
 int n=0;for(int i=0;i<16&&src[i];i++){if(i&&!(i%4))dst[n++]='-';dst[n++]=src[i];}dst[n]=0;
}
}
