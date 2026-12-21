#pragma once
#include "props.h"
#include <iomanip>
#include <chrono>
#include <sstream>
struct Scene{
    int number=0, place=1, start=0, count=0, idx=0, correct=-1, light=0, set=1, target=0;
    string key;int choices[3]={};map<string,float> marks;float dur=0;
    float at(const string& name,float fallback=-11.f) const{auto it=marks.find(name);return it==marks.end()?fallback:it->second;}
};
vector<Scene> story;vector<float> mouth;
void readScript(){
    ifstream input(root+"/edit/film.txt");if(!input)throw runtime_error("film.txt");
    string line;
    while(getline(input,line)){
        istringstream s(line);Scene c;
        s>>c.idx>>c.key>>c.number>>c.place>>c.set>>c.start>>c.count>>c.light>>c.correct>>c.target;
        for(int i=0;i<3;i++)s>>c.choices[i];
        float f;string name;while(s>>name>>f)c.marks[name]=f;
        c.dur=c.count/30.f;story.push_back(c);
    }
    ifstream track(root+"/edit/mouth.txt");float v;while(track>>v)mouth.push_back(v);
    if(story.empty()||mouth.size()!=size_t(story.back().start+story.back().count))throw runtime_error("Timing mismatch");
}
struct Camera{
    float zoom=1,pan=0,dy=0,depth=1;
    float x(float x)const{return (x-960)*zoom+960+pan;}
    float y(float y)const{return (y-576)*zoom+576+dy;}
    T at(float u,float v,float s,float z=0,float tilt=.112f)const{return stage(x(u),y(v),z,zoom*s,tilt);}
    void ground(float u,float v,float w,float h,float a=1)const{shadow(x(u),y(v),w*zoom,h*zoom,a);}
};
void glint(float x,float y,float r,float a=1){spot(x,y,r*4,r*4,0xffdd59,.29f*a);spot(x,y,r*1.52f,r*1.52f,0xfff8ae,.85f*a);spot(x,y,r,r,0xffffec,.97f*a);}
void magic(float x,float y,float rx,float ry,float t,float power=1){
    for(int j=0;j<15;j++){
        float k=t*2.1f+j*3.95f,g=sq(max(0.f,sinf(k))),q=j*2.4f+.23f*t;
        float s=1+.072f*cosf(k*.8f);float v=x+rx*s*cosf(q),w=y+ry*s*sinf(q);
        if(g>.005f)sparkle(v,w,5+16*g,power*g);
    }
}
void alphabet(string id,float x,float y,float sc=1,float opacity=1,float yaw=1){
    art("type/"+id,x,y,sc,opacity,yaw);
}
void garland(float t,float lit,float y,float scale=1,float center=960){
    T a=stage(center,y,1815,scale,0);V prev{};
    for(int i=0;i<35;i++){
        float u=(i-17)/17.f,x=u*927;float droop=58*(1-cosf((u+1)*TAU*1.5f));
        V p{x,-droop+3*sinf(3*t+i*.23f),0};
        if(i)stick(a,prev,p,3.2f,0x774332);
        if(i>0&&i<34){
            float f=ss(i-1,i-.1f,lit); T b=a.at(p).rz(sinf(t*2.44f+i*.56f)*.18f);
            int hue=(i%4==0?0x6bffef:i%4==1?0xffdb37:i%4==2?0xff8975:0xffb730);
            stick(b,O,{0,-21,0},2.5f,0x78472a);E(b,0,-16,0,9,6,8,0xaf5223);
            E(b,0,-33,0,14.5f,18,14,blend(0x8a6865,hue,f),f>.6?LIT:SATIN);
            V q=b({0,-33,0});if(f>.01f){glint(q.x,H-q.y,16*scale,f);if(lit<i+1.5f&&lit>i)sparkle(q.x,H-q.y,31,ss(i+1.5f,i,lit));}
        }prev=p;
    }
}
void skyBirds(float t,float x,float y,float size){
    for(int i=0;i<3;i++){
        T m=stage(x-i*44,y+(i==1?13:0)+9*sinf(3*t+.4f*i),-2400,size*(1-.13f*i),0);
        for(float s:{-1.f,1.f})bez(m,O,{13*s,16,0},{27*s,14*sinf(t*6.35f+i),0},3.7f,0x557386,SATIN,6);
    }
}
void setting(const Scene& c,Camera cam,float t){
    int set=c.set;float time=c.start/30.f+t;
    float skyS=1.077f+.49f*(cam.zoom-1),offset=.5f*cam.pan+13*sinf(t*.237f+c.idx*.98f);
    float rise=cam.dy*.62f;
    if(set==14){skyS=1.33f+.07f*cosf(.39f*t);offset=184-347*ss(0,c.dur,t);rise=32*sinf(t*.44f);}
    float left=clamp(offset,-(skyS-1)*954+4,(skyS-1)*954-4),top=clamp(rise,-(skyS-1)*528+4,(skyS-1)*528-4);
    decal(tex("sets/set"+to_string(set)),960+left,540+top,skyS,1,1,true);clearDepth();
    if(set==4||set==5||set==11||set==14){
        for(int i=0;i<87;i++){
            float phase=time*1.4f+i*53.2f;
            float x=318+randf(591*i+81)*1258+(set==4?22:9)*cosf(phase*.41f),y=(set==14?742:544)+randf(i*109+31)*(set==14?68:131);
            if((set==4&&x<1142)||(set==5&&x>1030)||(set==14&&(x<611||x>1230)))continue;
            float alpha=sq(.5f+.5f*cosf(phase*1.56f));
            float a=960+(x-960)*skyS+left,b=540+(y-540)*skyS+top;
            spot(a,b,9+28*alpha,1.8f+2*alpha,0xffffec,.83f*alpha);
            if(i%8==1)sparkle(a,b,11*alpha,.8f*alpha);
        }
    }
    if(set!=8&&set!=12&&set!=2&&set!=3){
        float u=fract(.023f*time+.35f);if(u<.5f)skyBirds(t,u*3422+115,217+39*sinf(1.6f*t),.76f);
    }
    if(set==12){
        for(int i=0;i<148;i++){
            float y=fract(t*.78f+randf(i*71))*1021;float x=randf(889*i)*2110-.22f*y;
            for(int k=0;k<29;k+=2)spot(x+k*.21f,y-k,2.2f,3.1f,0xdaffff,.43f);
        }
    }
    if(set!=14&&set!=8){
        for(int j=0;j<11;j++){
            float x=(j%2?1:0)*1910+(j%2?-1:1)*(38+19*j),y=940+8*j;
            float z=-(490+j*26);T a=cam.at(x,y,.74f+.36f*randf(j*83),z).rz(.12f*sinf(time*2+j*.84f));
            if(j%3!=0)flower(a,t+j,j%2?0xffc129:0xff85ab);else plant(a.scale(.67f),5,0x418f39);
        }
    }
    for(int i=0;i<24;i++){
        float x=randf(i*4917+c.place)*1920+58*sinf(time*.42f+i*91.44f),y=1080*fract(randf(i*359)-time*(.009f+.006f*randf(33+i)));
        float alpha=sq(.5f+.5f*sinf(time*2.38f+i*228.3f));
        if(set!=14)glint(x,y,2.1f+3.11f*alpha,alpha*.89f);
    }
}
void foreground(const Scene& c,Camera cam,float t){
    if(c.set!=8&&c.set!=14){
        float size=1.035f+.46f*(cam.zoom-1);
        art("sets/leaves",960+1.32f*cam.pan+19*sinf(.65f*t),540+9*cosf(t*.64f),size);
    }
}
void sparkAway(const Scene& c,float t,float center,float cy){
    // Return to the same string of lights on every departure. Leave the answer pause uncluttered.
    float beat=c.at("spark"),show=ss(c.at("together")-.05f,c.at("together")+.87f,t);
    if(show<=0)return;
    float k=ss(beat-.29f,beat+.54f,t),ignition=ss(beat+.34f,beat+.61f,t);
    const float scale=.69f;float y=25-152*(1-show);int lamp=c.light+1;
    garland(t,c.light+ignition,y,scale);
    float span=(lamp-17)/17.f;
    float tx=960+scale*927*span,ty=y+scale*(33+58*(1-cosf((span+1)*TAU*1.5f)));
    if(t<beat-.29f)return;
    for(int i=0;i<14;i++){
        float u=ss(beat-.29f+.013f*i,beat+.54f+.013f*i,t);
        float x=center+(tx-center)*u-55*sinf(PI*u),py=cy+(ty-cy)*u-51*sinf(PI*u);
        float f=(1-.062f*i)*ss(0,.18f,u)*ss(beat+.93f,beat+.58f,t);
        glint(x+9*sinf(i*5.8f),py+6*sinf(i*6.9f),17-i*.71f,f);
        if(i==0)sparkle(x,py,32+18*k,f);
    }
}
void table(T a){
    for(float s:{-1.f,1.f})tube(a,{s*144,6,0},{s*151,216,0},27,26,0xa85626);
    tube(a,{0,209,0},{0,241,0},268,272,0xca7238,SATIN,44);tube(a,{0,238,0},{0,250,0},272,275,0xffbc66,SATIN,44);
    for(int j=0;j<9;j++)sphere(a,{float(120+j*12),249,100},5,0xb56c29);
}
void leafBoat(T m,float t){
    T b=m.rz(.11f*sinf(t*3.56f));oval(b,104,17,47,LEAF);stick(b,O,{0,109,0},3.3f,BARK);
    panel(b({4,104,0}),b({4,29,0}),b({66,41,0}),b({15,89,0}),0xffbb24);
    stick(b,{-5,0,14},{94,0,14},3,0x427639);
}
void fenced(T a){
    for(int j:{-1,1}){T b=a.at(j*198,0,0);box(b.at(0,67,0),24,67,24,0xB65D2B);E(b,0,133,0,24,18,24,WOODL);}
    box(a.at(0,94,20),251,19,16,0xf3a95c);
}
void backAction(const Scene& c,Camera cam,float t,float z){
    int n=c.number;float p=c.at("guess",2.41f);
    if(n==2){
        T trunk=cam.at(1795,844,1,-930).rz(-.13f);tube(trunk,O,{0,950,0},195,163,BARK);
        for(int j=-2;j<=2;j++)spindle(trunk,{61.f*j,4,163-13.f*abs(j)},{58.f*j,921,144-16.f*abs(j)},7,12,0x864427);
        T hole=trunk.at(-118,389,146).ry(-.43f);oval(hole,127,174,29,0xbf793a);E(hole,0,0,13,112,146,27,0x432329);
        T bough=cam.at(1490,707,1,-530);stick(bough,{-233,0,73},{288,-17,0},44,WOOD);stick(bough,{203,-10,0},{331,56,0},33,WOOD);
        plant(bough.at(228,0,81).scale(.89f),6);
    }
    if(n==3){
        T b=cam.at(1675,773,1,-907).rz(-.082f);
        tube(b,O,{0,874,0},101,56,0xffe6bd);
        for(int i=0;i<10;i++){T ring=b.at(0,61+i*75,0).ry((i%2?1:-1)*.6f);oval(ring.at(0,0,94-3.6f*i),36,6,9,COCOA);}
        plant(b.at(-33,0,80).scale(1.89f),8);
    }
    if(n==6){
        cottage(cam.at(1719,722,.91f,-942).ry(-.31f),.8f*ss(.4f,2.1f,t));
        leafBoat(cam.at(925-438*ss(p+2.4f,p+10,t),691+4*cosf(3*t),.63f,-761),t);
    }
    if(n==8){
        T branch=cam.at(1353,286,1,-442).rz(.11f);stick(branch,{-160,223,0},{-39,65,0},23,BARK);stick(branch,{-39,65,0},{59,83,0},12,BARK);
        plant(branch.at(-20,83,7).rz(3.03f).scale(1.13f),8);
    }
    if(n==11||n==12||n==29){
        T picnic=cam.at(1415,890,1,-419,.30f).ry(-.1f);
        box(picnic,389,3,193,0xffeed8);
        for(int i=-5;i<=5;i++)box(picnic.at(i*67,4,0),17,1,191,0xff9680);
        for(int i=-2;i<=2;i++)box(picnic.at(0,6,i*77),388,1,18,0xe95a59);
        basket(cam.at(1744,843,.76f,-375,.19f));
    }
    if(n==13||n==15||n==16){
        for(int i=0;i<13;i++)flower(cam.at(702+i*83,811+27*sinf(i*6.62f),.78f+randf(68*i),-489),t*1.69f+i,i%2?0xffffff:0xffac36,8);
    }
    if(n==17)fenced(cam.at(1446,914,1,-451));
    if(n==20)bez(cam.at(1578,628,1,-472),{-135,33,0},{144,-365,21},{413,73,15},7,0xea3240);
    if(n==21){T a=cam.at(1448,861,1,-352,.17f);oval(a.at(0,0,0).rz(.021f),407,43,162,LEAF);stick(a,{-436,22,0},{377,30,0},6,0xacdd42);}
    if(n==22||n==23||n==32){
        cam.ground(1443,916,288,70);table(cam.at(1443,928,1,-448,.15f));
        if(n==23){T roll=cam.at(1644,674,.73f,-305);tube(roll,O,{0,203,0},103,103,0xeb5e5c);for(int j:{0,1})tube(roll,{0,j*209.f,0},{0,j*209.f+18,0},131,131,WOODL);}
        if(n==32)animal(cam.at(1761,686,.65f,-284).ry(-.34f),12,t,.52f);
    }
    if(n==26||n==27){
        T b=cam.at(n==26?1672:1523,864,n==26?.90f:1.11f,-925,.072f);
        balloon(b,t);basket(b);
    }
    if(n==33){
        T b=cam.at(1090,89,1,-563);stick(b,{613,19,0},{-327,-35,0},27,WOOD);
        for(int j=0;j<8;j++)leaf(b.at(114*j-221,-16,24).rz(.08f*sinf(t*2+j)),118,j%2?LEAF:PINE,1.32f+1.1f*j);
    }
}
