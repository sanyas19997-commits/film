// Tiny offline orthographic renderer. +Y is up; +Z points at the viewer.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <png.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
using namespace std;
namespace fs=std::filesystem;
using u32=uint32_t;
constexpr int W=1920,H=1080,N=W*H;
constexpr float PI=3.14159265f, TAU=2*PI;
inline float sat(float a){return min(1.f,max(0.f,a));}
inline float ss(float a,float b,float t){float u=sat((t-a)/(b-a));return u*u*(3-2*u);}
inline float sq(float a){return a*a;}
inline float bell(float t,float center,float r){return expf(-sq((t-center)/r));}
inline float win(float t,float a,float b,float c,float d){return ss(a,b,t)*(1-ss(c,d,t));}
inline float fract(float a){return a-floor(a);}
inline float randf(int i){uint32_t v=(uint32_t(i)+67u)*1597334677u;v^=v>>16;v*=0x7feb352du;v^=v>>15;return (v&0xffff)/65536.f;}
struct V{
    float x,y,z;
    V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
    V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
    V operator*(float d)const{return {x*d,y*d,z*d};}
    V operator/(float d)const{return *this*(1/d);}
};
const V X{1,0,0},Y{0,1,0},Z{0,0,1},O{0,0,0};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V a){return sqrtf(max(1.e-10f,dot(a,a)));}
inline V norm(V a){return a/len(a);}
inline V rgb(int c){return {float((c>>16)&255),float((c>>8)&255),float(c&255)};}
inline int channel(float x){return int(min(255.f,max(0.f,x)));}
inline int hex(V c){return (channel(c.x)<<16)|(channel(c.y)<<8)|channel(c.z);}
inline int tint(int c,float l){return hex(rgb(c)*l);}
inline int blend(int a,int b,float t){return hex(rgb(a)*(1-t)+rgb(b)*t);}
inline u32 rgba(V c){return 0xff000000u|(channel(c.z)<<16)|(channel(c.y)<<8)|channel(c.x);}
inline u32 pix(int c){return 0xff000000u|((c&255)<<16)|(c&65280)|(c>>16);}
inline u32 mixp(u32 a,u32 b,int f){
    const u32 m=0xff00ff;u32 g=256-f;
    return 0xff000000u|((((a&m)*g+(b&m)*f)>>8)&m)|(((a&65280)*g+(b&65280)*f)&0xff0000)>>8;
}
struct T{
    V p,i=X,j=Y,k=Z;
    V dir(V a)const{return i*a.x+j*a.y+k*a.z;}
    V operator()(V a)const{return p+dir(a);}
    T at(V a)const{return {(*this)(a),i,j,k};}
    T at(float x,float y,float z=0)const{return at({x,y,z});}
    T scale(float s)const{return {p,i*s,j*s,k*s};}
    T rx(float a)const{float c=cosf(a),s=sinf(a);return {p,i,j*c+k*s,k*c-j*s};}
    T ry(float a)const{float c=cosf(a),s=sinf(a);return {p,i*c-k*s,j,k*c+i*s};}
    T rz(float a)const{float c=cosf(a),s=sinf(a);return {p,i*c+j*s,j*c-i*s,k};}
};
T stage(float x,float y,float z=0,float s=1,float pitch=.115f){return T{{x,H-y,z}}.scale(s).rx(pitch);}
const int WHITE=0xfff9e7,CREAM=0xffdfa0,INK=0x372038,DARK=0x291b2b,BLUSH=0xff8774,GOLD=0xffb914,RED=0xe3393f,AQUA=0x159ba2,LEAF=0x73bb34,PINE=0x167553,WOOD=0xb96639,COCOA=0x6e3827,SKY=0x4bcbe8;
enum Mat{SATIN,GLASS,FELT,LIT,FLAT};
struct Photo{
    int w=0,h=0; vector<u32> data;
    void load(string file){
        png_image png{};png.version=PNG_IMAGE_VERSION;
        if(!png_image_begin_read_from_file(&png,file.c_str()))throw runtime_error("Read "+file+": "+png.message);
        png.format=PNG_FORMAT_RGBA;w=png.width;h=png.height;data.resize(w*h);
        if(!png_image_finish_read(&png,nullptr,data.data(),0,nullptr))throw runtime_error(png.message);
        png_image_free(&png);
    }
};
void writeimg(string path,const u32* pixels,int w=W,int h=H){
    png_image png{};png.version=PNG_IMAGE_VERSION;png.format=PNG_FORMAT_RGBA;png.width=w;png.height=h;
    if(!png_image_write_to_file(&png,path.c_str(),0,pixels,0,nullptr))throw runtime_error("PNG: "+path);
}
string root;
map<string,Photo> textures;
Photo& tex(string id){Photo& p=textures[id];if(!p.w)p.load(root+"/art/"+id+".png");return p;}
static u32 frame[N],tmp[N];static float depth[N];
inline void clearDepth(){fill(depth,depth+N,-100000.f);}
inline void reset(){fill(frame,frame+N,0);clearDepth();}
// Orthographic ray-quadric intersection. Solve the z quadratic after projecting each row.
inline V shade(V col, V n,Mat mat,float h=0){
    if(mat==FLAT)return col;
    float d=-.43f*n.x+.755f*n.y+.493f*n.z;
    float side=sat(.52f*n.x+.72f*n.y-.44f*n.z);
    float rim=1-n.z;
    float spec=sat(-.265f*n.x+.437f*n.y+.859f*n.z);
    float key=.63f+.395f*sat(.71f*d+.31f)+.113f*sat(n.y+.1f)+.037f*n.z;
    float r=side*side*.54f+sq(rim)*.19f*(.78f+.22f*n.y);
    float glow=sq(sq(sq(spec)));
    V fill=V{10,7,20}*(.5f-.5f*n.y)+V{255,220,129}*r;
    if(mat==GLASS)fill=fill+V{230,223,219}*(glow*glow*.16f+sq(sq(glow))*.48f);
    else if(mat==SATIN)fill=fill+V{22,19,16}*sq(glow);
    else if(mat==FELT){key+=h;fill=fill+V{37,23,15}*(sq(rim)*.55f+glow*.25f);}
    else if(mat==LIT){key=.97f+.14f*d;fill=fill+V{60,52,42}*glow;}
    return col*key+fill;
}
void oval(const T& m,float w,float h,float d,int color,Mat mat=SATIN){
    V p=m.p;float sc2=dot(m.i,m.i);
    if(sc2<.00002f || min({w,h,d})<=0)return;
    V a=m.i*w,b=m.j*h,c=m.k*d;
    float yy=sqrtf(a.y*a.y+b.y*b.y+c.y*c.y),xx=sqrtf(a.x*a.x+b.x*b.x+c.x*c.x);
    if(p.x+xx<0||p.x-xx>=W||p.y+yy<0||p.y-yy>=H)return;
    a=a/dot(a,a);b=b/dot(b,b);c=c/dot(c,c);
    V u{a.x,b.x,c.x},v{a.y,b.y,c.y},l{a.z,b.z,c.z};
    float iz=1/dot(l,l), zx=dot(u,l)*iz,zy=dot(v,l)*iz;
    V U=u-l*zx,VV=v-l*zy;
    float A=dot(U,U)*iz,B=dot(U,VV)*iz,C=dot(VV,VV)*iz;
    float slope=B/A,M=C-slope*B;
    int start=max(0,int(ceilf(p.y-yy-.5f))),last=min(H-1,int(p.y+yy-.5f));
    V col=rgb(color);
    for(int y=start;y<=last;y++){
        float dy=y+.5f-p.y,mid=-slope*dy,half2=(iz-M*dy*dy)/A;
        if(half2<=0)continue;
        float half=sqrtf(half2);int x0=max(0,int(ceilf(p.x+mid-half-.5f))),x1=min(W-1,int(p.x+mid+half-.5f));
        int off=(H-1-y)*W;float term=p.z-zy*dy;
        for(int x=x0;x<=x1;x++){
            float dx=x+.5f-p.x;
            float lift=sqrtf(max(0.f,A*(half2-sq(dx-mid))));
            float z=term-zx*dx+lift;int index=off+x;
            if(z<=depth[index])continue;
            V grad{A*dx+B*dy+zx*lift,B*dx+C*dy+zy*lift,lift};V n=norm(grad);
            float grain=0;
            if(mat==FELT){unsigned seed=uint32_t(int(dx*1.3f+2032))*987431u+uint32_t(int(dy+2302))*1892737u;seed^=seed>>11;grain=((seed*1526797191u>>24)-127.f)*.00016f;}
            u32 out=rgba(shade(col,n,mat,grain));
            if((x==x0||x==x1||abs(dy)>yy-.9f)&&(frame[index]>>24)){
                float cover=min(1.f,.5f+min(half-abs(dx-mid),yy-abs(dy)));
                out=mixp(frame[index],out,int(cover*256));
            }
            depth[index]=z;frame[index]=out;
        }
    }
}
inline void E(T m,float x,float y,float z,float w,float h,float d,int c,Mat mat=SATIN){oval(m.at(x,y,z),w,h,d,c,mat);}
inline void sphere(T m,V v,float r,int c,Mat mat=SATIN){oval(m.at(v),r,r,r,c,mat);}
struct Vert{V p,c;};
void tri(Vert a,Vert b,Vert c){
    V u=b.p-a.p,v=c.p-a.p;float det=u.x*v.y-u.y*v.x;
    if(fabsf(det)<.00002f)return;
    int x0=max(0,int(floorf(min({a.p.x,b.p.x,c.p.x})))),x1=min(W-1,int(max({a.p.x,b.p.x,c.p.x})));
    int y0=max(0,int(floorf(min({a.p.y,b.p.y,c.p.y})))),y1=min(H-1,int(max({a.p.y,b.p.y,c.p.y})));
    for(int y=y0;y<=y1;y++){
        int off=(H-1-y)*W;float dy=y+.5f-a.p.y;
        for(int x=x0;x<=x1;x++){
            float dx=x+.5f-a.p.x;float l=(dx*v.y-dy*v.x)/det,r=(u.x*dy-u.y*dx)/det;
            if(l<-.00005f||r<-.00005f||l+r>1.00005f)continue;
            float z=a.p.z+u.z*l+v.z*r;int index=off+x;
            if(z>depth[index]){depth[index]=z;frame[index]=rgba(a.c*(1-l-r)+b.c*l+c.c*r);}
        }
    }
}
void panel(V a,V b,V c,V d,int color,Mat mat=SATIN){
    V n=norm(cross(b-a,d-a));if(n.z<0)n=n*(-1);
    V col=shade(rgb(color),n,mat);tri({a,col},{b,col},{c,col});tri({a,col},{c,col},{d,col});
}
void box(T m,float w,float h,float d,int c){
    V t=m.i*w,u=m.j*h,v=m.k*d;
    auto face=[&](V r,V a,V b){V p=m.p+r*(r.z>=0?1:-1);panel(p-a-b,p+a-b,p+a+b,p-a+b,c);};
    face(t,u,v);face(u,t,v);face(v,t,u);
}
T along(T m,V a,V b){V y=norm(b-a),z=norm(cross(fabsf(y.x)<.94f?X:Z,y));V x=cross(y,z);return {m(a),m.dir(x),m.dir(y),m.dir(z)};}
void spindle(T m,V a,V b,float w,float d,int c,Mat mat=SATIN){T f=along(m,a,b);oval(f.at(0,len(b-a)*.5f),w,len(b-a)*.5f,d,c,mat);}
void tube(T m,V a,V b,float r,float s,int col,Mat mat=SATIN,int num=24,bool caps=true){
    float h=len(b-a);if(h<.001f)return;
    T f=along(m,a,b);V p=f.p,q=m(b),rgbCol=rgb(col);Vert v0,v1;
    for(int i=0;i<=num;i++){
        float theta=TAU*i/num;V n=f.i*cosf(theta)+f.k*sinf(theta);
        V base=shade(rgbCol,norm(n+f.j*((r-s)/h)),mat);
        Vert low{p+n*r,base},high{q+n*s,base};
        if(i){tri(v0,v1,high);tri(v0,low,high);if(caps){if(r>.01f)tri({p,shade(rgbCol,norm(f.j)*-1,mat)},{v0.p,shade(rgbCol,norm(f.j)*-1,mat)},{low.p,shade(rgbCol,norm(f.j)*-1,mat)});if(s>.01f)tri({q,shade(rgbCol,norm(f.j),mat)},{v1.p,shade(rgbCol,norm(f.j),mat)},{high.p,shade(rgbCol,norm(f.j),mat)});}}
        v0=low;v1=high;
    }
}
void stick(T m,V a,V b,float r,int c,Mat mat=SATIN){
    tube(m,a,b,r,r,c,mat,r>10?16:10,false);sphere(m,a,r,c,mat);sphere(m,b,r,c,mat);
}
void bez(T m,V a,V b,V c,float r,int color,Mat mat=SATIN,int segments=12){
    V q=a;for(int k=1;k<=segments;k++){float t=k/float(segments);V h=a*sq(1-t)+b*(2*t*(1-t))+c*sq(t);stick(m,q,h,r,color,mat);q=h;}
}
void hoop(T m,float w,float h,float r,int c,Mat mat=SATIN,float a0=0,float a1=TAU,int steps=36){
    V last{};for(int i=0;i<=steps;i++){float a=a0+(a1-a0)*i/steps;V pt{cosf(a)*w,sinf(a)*h,0};if(i)stick(m,last,pt,r,c,mat);last=pt;}
}
void spot(float x,float y,float w,float h,int c,float alpha){
    if(w<.2f||h<.2f||alpha<.001f)return;
    int x0=max(0,int(x-w)),x1=min(W-1,int(x+w)),y0=max(0,int(y-h)),y1=min(H-1,int(y+h));u32 p=pix(c);
    for(int j=y0;j<=y1;j++){
        float v=1-sq((j-y)/h);if(v<=0)continue;
        for(int i=x0;i<=x1;i++){float e=v-sq((i-x)/w);if(e>0){int idx=j*W+i;frame[idx]=mixp(frame[idx],p,int(e*e*alpha*256));}}
    }
}
void shadow(float x,float y,float w,float h,float intensity=1){
    spot(x+w*.085f,y-3,w*1.45f,h*1.24f,0x431e2d,.24f*intensity);
    spot(x,y,w,h,0x351729,.38f*intensity);
}
void sparkle(float x,float y,float r,float t,int c=0xfff6a7){
    if(t<.01f||r<.7f)return;spot(x,y,r*1.68f,r*1.68f,c,t*.23f);
    for(int v=-int(r);v<=int(r);v++){
        int yy=int(y)+v;if(yy<0||yy>=H)continue;float a=fabsf(v/r);int width=int((1-a)*(1-a)*(1-a)*.82f*r);
        for(int i=max(0,int(x)-width);i<=min(W-1,int(x)+width);i++)frame[yy*W+i]=mixp(frame[yy*W+i],pix(a<.48f?0xffffea:c),int(t*250));
    }
}
// PNG planes: centered bilinear lookup for set paintings and lettering.
inline u32 lerpPix(u32 v,u32 w,unsigned f){
    unsigned g=256-f;const u32 mask=0x00ff00ff;
    return ((((v&mask)*g+(w&mask)*f)>>8)&mask)|((((v>>8)&mask)*g+((w>>8)&mask)*f)&0xff00ff00);
}
void decal(const Photo& img,float cx,float cy,float sc=1,float alpha=1,float squish=1,bool opaque=false){
    if(sc<.003f||alpha<.003f)return;
    float sy=1.f/sc,sx=sy/squish,left=cx-img.w*.5f*sc*squish,top=cy-img.h*.5f*sc;
    int x0=max(0,int(ceilf(left))),x1=min(W,int(left+(img.w-1)*sc*squish));
    int y0=max(0,int(ceilf(top))),y1=min(H,int(top+(img.h-1)*sc));
    int opacity=int(256*sat(alpha));int at[W],fu[W];
    for(int i=x0;i<x1;i++){float u=(i-left)*sx;at[i]=min(img.w-2,int(u));fu[i]=int(fract(u)*256);}
    for(int j=y0;j<y1;j++){
        float v=(j-top)*sy;int fv=int(fract(v)*256);const u32* src=img.data.data()+min(img.h-2,int(v))*img.w;
        u32* target=frame+j*W;
        for(int i=x0;i<x1;i++){
            int x=at[i],f=fu[i];u32 a=src[x],b=src[x+1],c=src[x+img.w],d=src[x+img.w+1];
            if(!opaque&&!((a|b|c|d)>>24))continue;
            u32 out=lerpPix(lerpPix(a,b,f),lerpPix(c,d,f),fv);
            if(opaque)target[i]=out;else{int strength=((out>>24)*opacity+127)/255;target[i]=(strength==256?out:mixp(target[i],out,strength));}
        }
    }
}
void art(string id,float x,float y,float scale=1,float alpha=1,float squish=1){decal(tex(id),x,y,scale,alpha,squish);}
// Ambient contact darkening. Sample different scales only in front of the geometry.
void contact(){
    for(int y=12;y<H-12;y++)for(int i=y*W+12;i<(y+1)*W-12;i++){
        float z=depth[i];if(z< -9000)continue;
        float occlusion=0;
        for(int k:{3,-3,W*3,-W*3,10,-10,10*W,-10*W,6*W+6,-6*W-6,6*W-6,-6*W+6}){
            float dd=depth[i+k]-z;
            if(dd>7&&dd<90)occlusion+=min(1.f,(dd-7)*.076f)*(1-dd/90);
        }
        if(occlusion>.3f)frame[i]=mixp(frame[i],pix(0x341732),int(occlusion*13));
    }
}
