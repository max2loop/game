#pragma once
#include "gl.h"
constexpr int D=384,C=32,N=D/C,Y=64,O=D/2,L=D*D,T=L*Y;
enum Material:U {MASON=0,GLASS=1,WOOD=2,LEAF=3,METAL=4,LAMP=5,STONE=6,BARREL=7};
U cells[T];
bool dirty[N*N];
bool inside(int x,int y,int z){return U(x+O)<D&&U(z+O)<D&&U(y)<Y;}
int id(int x,int y,int z){return x+O+(z+O)*D+y*L;}
int cx(int i){return i%D-O;}
int cz(int i){return i/D%D-O;}
int cy(int i){return i/L;}
V coord(int i){return pos(cx(i),cy(i),cz(i));}
U get(int x,int y,int z){return inside(x,y,z)?cells[id(x,y,z)]:0;}
U at(V p){return get(fl(p.x),fl(p.y),fl(p.z));}
void mark(int x,int z){
 for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)if(inside(x+a,0,z+b))dirty[(x+a+O)/C+(z+b+O)/C*N]=true;
}
U shade(U c,float f){return U(mn(255,(c>>16&255)*f))*65536+U(mn(255,(c>>8&255)*f))*256+U(mn(255,(c&255)*f));}
struct Chunk{U a,b;int n;};
Chunk chunks[N*N];
struct Vert{short x,y,z;B r,g,b,mat; signed char nx,ny,nz,ao;};
constexpr int MAXQ=110000;
Vert verts[MAXQ*4];
U indices[MAXQ*6],ibo;
struct Box{Frame f;V c;float glow;};
Box boxes[65000];int nb;
void box(Frame f,V p,V size,U color,float light=0){
 if(nb>=65000)return;
 boxes[nb++]={{f.at(p),f.x*size.x,f.y*size.y,f.z*size.z},rgb(color&0xffffff),light};
}
void cube(V p,V size,U color,float light=0){box(frame(p),{},size,color,light);}
void rod(V a,V b,float w,U col,float light=0){
 V z=(b-a).unit(),x=cross(ab(z.y)>.96?east:up,z).unit();
 box({(a+b)*.5f,x,cross(z,x),z},{},{w,w,(b-a).len()},col,light);
}
const int normal[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
const int offsets[6]={1,-1,L,-L,D,-D};
int corner[4][2]={{0,0},{1,0},{1,1},{0,1}};
void bake(int k){
 int sx=k%N*C-O,sz=k/N*C-O,n=0;
 for(int y=0;y<Y;y++)for(int z=sz;z<sz+C;z++)for(int x=sx;x<sx+C;x++){
  int i=id(x,y,z);U v=cells[i];if(!v)continue;
  U m=v>>24,col=shade(v,1.f+(int(hash(i)%17)-8)*(m==GLASS?.003f:m==LEAF?.013f:.005f));
  for(int j=0;j<6;j++){
   auto d=normal[j];int a=x+d[0],b=y+d[1],c=z+d[2];
   if(b<0||get(a,b,c)||n>=MAXQ)continue;
   auto u=normal[((j/2+1)%3)*2+(j%2)],w=normal[((j/2+2)%3)*2];
   for(int l=0;l<4;l++){
    int t=corner[l][0]*2-1,h=corner[l][1]*2-1;
    int dx=t*u[0],dy=t*u[1],dz=t*u[2],ex=h*w[0],ey=h*w[1],ez=h*w[2];
    int o1=!!get(a+dx,b+dy,c+dz),o2=!!get(a+ex,b+ey,c+ez),o3=!!get(a+dx+ex,b+dy+ey,c+dz+ez);
    int ao=o1&&o2?3:o1+o2+o3;
    verts[n*4+l]={(short)(x+(1+d[0]+dx+ex)/2),(short)(y+(1+d[1]+dy+ey)/2),(short)(z+(1+d[2]+dz+ez)/2),B(col>>16),B(col>>8),B(col),B(m),(signed char)d[0],(signed char)d[1],(signed char)d[2],(signed char)(100-ao*13)};
   }
   n++;
  }
 }
 Chunk& q=chunks[k];q.n=n*6;
 if(!q.a){
  q.a=vao();q.b=buf();attr(0,3,sizeof(Vert),0,0x1402);attr(1,4,sizeof(Vert),6,UBYTE);
  attr(2,4,sizeof(Vert),10,0x1400);glBindBuffer(ELEMENTS,ibo);
 }
 glBindBuffer(ARRAY,q.b);glBufferData(ARRAY,n*4*sizeof(Vert),verts,STATIC);dirty[k]=false;
}
const char skyVS[]=R"(#version 330 core
out vec2 uv;
void main(){uv=vec2(gl_VertexID==1?3:-1,gl_VertexID==2?3:-1);gl_Position=vec4(uv,1.,1.);}
)";
const char skyFS[]=R"(#version 330 core
in vec2 uv;out vec4 frag;
uniform vec3 dx,dy,dz,sun;
uniform float time;
float hash(vec2 p){vec3 a=fract(vec3(p.xyx)*.1031);a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);}
void main(){
 vec3 d=normalize(dz+dx*uv.x+dy*uv.y);
 float h=max(d.y,0.),s=max(0.,dot(sun,d));
 vec3 c=mix(vec3(1.,.876,.69),vec3(.243,.643,.88),sqrt(smoothstep(-.05,.72,h)));
 c+=vec3(.4,.26,.12)*pow(s,7.)+vec3(1.,.8,.47)*pow(s,170.)+.6*smoothstep(.997,.998,s);
 if(h>.04){
  vec2 p=d.xz/(h+.015)*vec2(2.,3.8)+vec2(time*.013,0.);
  vec2 k=floor(p*9.)/9.;
  float cloud=hash(floor(k))*.56+hash(floor(k*2.))*.3+hash(floor(k*4.))*.14;
  c=mix(c,vec3(1.,.994,.936),smoothstep(.59,.77,cloud)*.68*smoothstep(.04,.25,h));
 }
 frag=vec4(c,1);
}
)";
const char voxelVS[]=R"(#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec4 cm;
layout(location=2) in vec4 na;
uniform mat4 vp;
out vec3 world,norm,col;
out float ao,glow,glass;
void main(){
 world=p;norm=na.xyz;col=cm.xyz/255.;ao=na.w*.01;glow=cm.w==5.?1.:0.;glass=cm.w==1.?1.:0.;
 gl_Position=vp*vec4(world,1.);
}
)";
const char boxVS[]=R"(#version 330 core
layout(location=0) in vec3 p;layout(location=1) in vec3 n;
layout(location=2) in vec3 center;layout(location=3) in vec3 x;
layout(location=4) in vec3 y;layout(location=5) in vec3 z;layout(location=6) in vec4 c;
uniform mat4 vp;
out vec3 world,norm,col;
out float ao,glow,glass;
void main(){
 mat3 m=mat3(x,y,z); world=center+m*p;norm=normalize(m*n);col=c.xyz;ao=1.;glow=c.w;glass=0.;gl_Position=vp*vec4(world,1.);
}
)";
const char solidFS[]=R"(#version 330 core
in vec3 world,norm,col;in float ao,glow,glass;
out vec4 frag;uniform sampler2DShadow depthMap;
uniform mat4 lightVP;uniform vec3 eye,sun,flare;
uniform float shadowOn,power,gun;
float shadow(){
 vec3 q=(lightVP*vec4(world+norm*.115,1.)).xyz*.5+.5;
 if(shadowOn<.5||max(abs(q.x-.5),abs(q.y-.5))>.498)return 1.;
 float s=0.;
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)s+=texture(depthMap,q+vec3(float(i)*.00041,float(j)*.00041,-.00015));
 return s*.11111;
}
float hash(vec3 p){p=fract(p*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);}
void main(){
 vec3 dir=world-eye;
 float diff=max(dot(norm,sun),0.);
 float sh=gun>.5?.85:diff>0.?shadow():0.;
 vec3 ambient=vec3(.57,.633,.75)+norm.y*.136+norm.x*.026;
 vec3 c=col*(ambient+vec3(.61,.525,.346)*sh*diff)*ao;
 vec3 ref=reflect(normalize(dir),norm);
 if(glass>.5)c=mix(c,vec3(.45,.76,.9),clamp(ref.y*.5+.17,0.,.48))+.18*pow(max(0.,dot(ref,sun)),16.);
 c=mix(c,col*1.25,clamp(glow,0.,1.));
 if(gun<.5)c+=(hash(floor((world+norm*.02)*5.))-.5)*.032;
 c+=vec3(1.,.49,.12)*power/(1.+dot(world-flare,world-flare)*.042);
 float d=length(dir);
 float fog=gun>.5?0.:1.-exp(-d*d*.000025);
 c=mix(c,vec3(.79,.839,.85)+vec3(.19,.084,.013)*max(dot(normalize(dir),sun),0.),fog);
 frag=vec4(c,1.);
}
)";
U vp1,vp2,dp1,dp2,sky,shadowTex,shadowFbo,boxVao,boxBuf;
#ifdef MOBILE
extern "C" void glDrawBuffers(int,const U*);
constexpr int RES=1024;
#else
constexpr int RES=2048;
#endif
void startRender(){
 sun=xyz(-.62f,.86f,.45f).unit();
 sky=prog(skyVS,skyFS);vp1=prog(voxelVS,solidFS);vp2=prog(boxVS,solidFS);
 const char depthFrag[]="#version 330 core\nvoid main(){}";
 dp1=prog(voxelVS,depthFrag);dp2=prog(boxVS,depthFrag);
 boxVao=vao();buf();
 static V v[72];int t=0;
 for(int j=0;j<6;j++){
  auto d=normal[j],u=normal[((j/2+1)%3)*2+j%2],w=normal[((j/2+2)%3)*2];
  for(int l=0;l<6;l++){
   int a=l==3?0:l>=4?l-2:l;
   float s=corner[a][0]-.5f,h=corner[a][1]-.5f;
   V n=xyz(d[0],d[1],d[2]);v[t++]=n*.5f+xyz(u[0],u[1],u[2])*s+xyz(w[0],w[1],w[2])*h;v[t++]=n;
  }
 }
 glBufferData(ARRAY,sizeof(v),v,STATIC);attr(0,3,24,0);attr(1,3,24,12);
 boxBuf=buf();for(int i=0;i<5;i++)attr(2+i,i==4?4:3,sizeof(Box),i*12,FLOAT,0,1);
 ibo=buf(ELEMENTS);for(int i=0;i<MAXQ;i++){
  U* a=indices+6*i;a[0]=a[3]=i*4;a[1]=a[0]+1;a[4]=a[2]=a[0]+2;a[5]=a[0]+3;
 }
 glBufferData(ELEMENTS,sizeof(indices),indices,STATIC);
 glGenTextures(1,&shadowTex);glBindTexture(TEX,shadowTex);
 glTexImage2D(TEX,0,0x81A6,RES,RES,0,0x1902,0x1405,nullptr);
 texParam(0x2801,0x2601);texParam(0x2800,0x2601);texParam(0x2802,0x812F);texParam(0x2803,0x812F);texParam(0x884C,0x884E);texParam(0x884D,0x0203);
 glGenFramebuffers(1,&shadowFbo);glBindFramebuffer(FBO,shadowFbo);glFramebufferTexture2D(FBO,0x8D00,TEX,shadowTex,0);
#ifdef MOBILE
 U none=0;glDrawBuffers(1,&none);
#else
 glDrawBuffer(0);
#endif
 glReadBuffer(0);
 if(glCheckFramebufferStatus(FBO)!=0x8CD5)fatal("Shadow buffer unavailable");
 glBindFramebuffer(FBO,0);glBlendFunc(0x0302,0x0303);
}
V flare;float power;
M lightVP;
void setup(U s,M m,bool gun=false){
 glUseProgram(s);mat(s,"vp",m);mat(s,"lightVP",lightVP);
 vec(s,"eye",gun?V{}:eye);vec(s,"sun",gun?V{-.55f,.81f,.23f}:sun);vec(s,"flare",gun?V{0,0,-1}:flare);
 uniF(s,"power",gun?0:power);uniF(s,"shadowOn",shadows);uniF(s,"gun",gun);
}
void upload(){glBindBuffer(ARRAY,boxBuf);glBufferData(ARRAY,nb*sizeof(Box),boxes,DYNAMIC);}
void drawBoxes(){glBindVertexArray(boxVao);glDrawArraysInstanced(TRIS,0,36,nb);}
void render(){
 for(int i=0;i<N*N;i++)if(dirty[i])bake(i);
 upload();
 glEnable(CULL);glEnable(DEPTH);glDisable(BLEND);
 V center=eye-view.z*35;center.y=rooftop?DECK+6:14;center.x=fl(center.x);center.z=fl(center.z);
 lightVP=lightCamera(sun,center,113);
 float aspect=float(sw)/sh,h=tan(lens*.5);
 for(int pass=shadows?0:1;pass<2;pass++){
  M m=pass?camera(view,lens,aspect,.11,490):lightVP;
  if(!pass){
   glBindTexture(TEX,0);glBindFramebuffer(FBO,shadowFbo);glViewport(0,0,RES,RES);glClear(256);
   glEnable(0x8037);glPolygonOffset(1.3,1.3);
  }else{
   glBindFramebuffer(FBO,0);glViewport(0,0,sw,sh);glClear(256);glDisable(0x8037);glDisable(DEPTH);
   glBindTexture(TEX,shadowTex);glUseProgram(sky);glBindVertexArray(boxVao);vec(sky,"dx",view.x*(h*aspect));vec(sky,"dy",view.y*h);vec(sky,"dz",-view.z);vec(sky,"sun",sun);uniF(sky,"time",tm);
   glDrawArrays(TRIS,0,3);glEnable(DEPTH);setup(vp1,m);
  }
  if(!pass){glUseProgram(dp1);mat(dp1,"vp",m);}
  for(int i=0;i<N*N;i++){
   V p=xyz(i%N*C+C/2-O,24,i/N*C+C/2-O)-eye;
   float dep=-dot(p,view.z);
   if(pass&&(dep< -44||ab(dot(p,view.x))>dep*h*aspect+45*(1+h*aspect)||ab(dot(p,view.y))>dep*h+45*(1+h)||p.len2()>sq(403)))continue;
   auto& c=chunks[i];glBindVertexArray(c.a);glDrawElements(TRIS,c.n,0x1405,nullptr);
  }
  if(!pass){glUseProgram(dp2);mat(dp2,"vp",m);}else setup(vp2,m);
  drawBoxes();
 }
}
