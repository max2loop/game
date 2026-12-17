#pragma once
#include "base.h"
#define API11(X) \
 X(void,ClearColor,float,float,float,float) X(void,Clear,U) X(void,Viewport,int,int,int,int) X(void,DepthFunc,U) X(void,Enable,U) X(void,Disable,U) X(void,BlendFunc,U,U) X(void,CullFace,U) X(void,PolygonOffset,float,float) X(void,DepthMask,B) X(void,GenTextures,int,U*) X(void,BindTexture,U,U) X(void,TexParameteri,U,U,int) X(void,TexImage2D,U,int,int,int,int,int,U,U,const void*) X(void,DrawArrays,U,int,int) X(void,DrawElements,U,int,U,const void*) X(void,ReadBuffer,U) X(void,DrawBuffer,U) X(void,ReadPixels,int,int,int,int,U,U,void*) X(U,GetError)
#define API3(X) \
 X(void,GenBuffers,int,U*) X(void,BindBuffer,U,U) X(void,BufferData,U,I64,const void*,U) X(void,GenVertexArrays,int,U*) X(void,BindVertexArray,U) X(void,EnableVertexAttribArray,U) X(void,VertexAttribPointer,U,int,U,B,int,const void*) X(void,VertexAttribDivisor,U,U) X(void,DrawArraysInstanced,U,int,int,int) X(U,CreateShader,U) X(void,ShaderSource,U,int,const char*const*,const int*) X(void,CompileShader,U) X(void,GetShaderiv,U,U,int*) X(void,GetShaderInfoLog,U,int,int*,char*) X(U,CreateProgram) X(void,AttachShader,U,U) X(void,LinkProgram,U) X(void,GetProgramiv,U,U,int*) X(void,GetProgramInfoLog,U,int,int*,char*) X(void,UseProgram,U) X(int,GetUniformLocation,U,const char*) X(void,UniformMatrix4fv,int,int,B,const float*) X(void,Uniform1f,int,float) X(void,Uniform3f,int,float,float,float) X(void,Uniform1i,int,int) X(void,GenFramebuffers,int,U*) X(void,BindFramebuffer,U,U) X(void,FramebufferTexture2D,U,U,U,U,int) X(U,CheckFramebufferStatus,U) X(void,GenerateMipmap,U)
#define FUNC(t,n,...) extern "C" t gl##n(__VA_ARGS__);
API11(FUNC)
#ifdef WIN
#define PROC(t,n,...) t (*gl##n)(__VA_ARGS__);
API3(PROC)
#else
API3(FUNC)
#endif
const U ARRAY=0x8892,ELEMENTS=0x8893,FLOAT=0x1406,UBYTE=0x1401,TEX=3553,TRIS=4,DYNAMIC=0x88E0,STATIC=0x88E4,FBO=0x8D40,DEPTH=0x0B71,CULL=0x0B44,BLEND=0x0BE2;
U vao(){U a;glGenVertexArrays(1,&a);glBindVertexArray(a);return a;}
U buf(U type=ARRAY){U b;glGenBuffers(1,&b);glBindBuffer(type,b);return b;}
void attr(U n,int count,int stride,Size off,U type=FLOAT,int norm=0,int div=0){
 glEnableVertexAttribArray(n);glVertexAttribPointer(n,count,type,norm,stride,(void*)off);if(div)glVertexAttribDivisor(n,div);
}
char logbuf[4096];
U prog(const char* v,const char* f){
 U p=glCreateProgram();int status;
 for(int k=0;k<2;k++){
  U s=glCreateShader(k?0x8B30:0x8B31);
  const char* text=k?f:v;
#ifdef MOBILE
  const char* parts[]={"#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2DShadow;\n",strchr(text,'\n')+1};
  glShaderSource(s,2,parts,0);
#else
  glShaderSource(s,1,&text,0);
#endif
  glCompileShader(s);glGetShaderiv(s,0x8B81,&status);
  if(!status){glGetShaderInfoLog(s,4095,0,logbuf);fatal(logbuf);}
  glAttachShader(p,s);
 }
 glLinkProgram(p);glGetProgramiv(p,0x8B82,&status);
 if(!status){glGetProgramInfoLog(p,4095,0,logbuf);fatal(logbuf);}
 return p;
}
void mat(U p,const char* n,M m){glUniformMatrix4fv(glGetUniformLocation(p,n),1,0,m.a);}
void vec(U p,const char* n,V v){glUniform3f(glGetUniformLocation(p,n),v.x,v.y,v.z);}
void uniF(U p,const char* n,float v){glUniform1f(glGetUniformLocation(p,n),v);}
void texParam(U what,int val){glTexParameteri(TEX,what,val);}
