#pragma once
#include "animals.h"
void toyDuck(T m,float t){
    int yellow=0xffc112;
    T a=m.at(0,67,0).ry(-.43f);box(a,143,12,87,0x04b7bd);
    for(int i:{-1,1})for(int z:{-1,1}){
        T w=a.at(i*99,-21,z*87).rz(t*2);
        tube(w,{0,0,-13},{0,0,13},42,42,0xe73c32,SATIN,24);
        E(w,0,0,12,26,26,12,0xffda57,GLASS);sphere(w,{0,0,21},10,TEAL);
        for(int k:{-1,1})E(w,0,k*31,13,4,4,4,CREAM);
    }
    E(a,0,103,0,139,96,89,yellow,GLASS);oval(a.at(106,146,0).rz(-1.02f),34,71,44,yellow);
    oval(a.at(21,111,66).rz(.31f),81,46,26,0xff9811,GLASS);
    T f=a.at(-68,218+5*sinf(3.74f*t),0).rz(.11f*sinf(3*t));oval(f,94,87,94,yellow,GLASS);
    pairEyes(f.at(0,9,84),35,20,t,1.3f);
    E(f,0,-23,90,54,17,47,0xff6518,GLASS);E(f,0,-41,86,45,11,37,0xeb5916);
    bez(a,{-133,1,0},{-152,-87,186},{-226,-23,98},4,RED);
}
void yogurt(T m,float t){
    T a=m.rx(.19f).ry(.22f*sinf(t*1.4f));tube(a,O,{0,229,0},107,146,0xea5382,SATIN,47);
    tube(a,{0,43,0},{0,187,0},116,141,WHITE,SATIN,47);
    tube(a,{0,218,0},{0,238,0},155,155,0xfafffc,SATIN,46);
    E(a,0,238,0,142,18,143,0xffe3eb);E(a,0,251,0,112,22,109,0xfff3fb);E(a,15,270,7,81,33,69,0xffedf2);
    T spoon=a.at(59,238,-61).rz(-.34f-.1f*sinf(t*3.1f));stick(spoon,O,{0,145,0},9,0x9bb5c6,GLASS);
    E(spoon,0,139,0,13,32,11,0x69b1c0,GLASS);
    for(int i=0;i<2;i++){
        T berry=i==0?a.at(-17,294,16).rz(.28f):a.at(0,111,133).rz(-.29f).scale(.87f);
        E(berry,0,0,0,43,51,36,0xec174a,GLASS);for(int j=-1;j<=1;j++)leaf(berry.at(0,36,0),31,LEAF,1.08f*j);
        for(int j=0;j<9;j++)E(berry,(j%3-1)*18,-24+18*(j/3),31-abs(j%3-1)*3,2.6f,4,5,CREAM);
    }
}
void torchLight(T m,float t){
    T a=m.rz(.59f+.22f*sinf(2.8f*t)).ry(-.11f);
    tube(a,{0,-156,0},{0,47,0},49,49,TEAL,SATIN,34);tube(a,{0,-162,0},{0,-141,0},54,54,TEALD);
    tube(a,{0,47,0},{0,129,0},51,89,0xf96128,SATIN,34);
    tube(a,{0,115,0},{0,148,0},94,94,0xff9a18,SATIN,34);
    E(a,0,147,0,81,12,81,0xffffb5,LIT);E(a,0,1,47,17,24,8,0xffe553,GLASS);
    V pt=a({0,168,0});float s=len(m.i)*(.53f+.47f*ss(1.3f,2.81f,t));spot(pt.x,H-pt.y,141*s,141*s,0xfff7ac,.64f);
    for(int j=0;j<9;j++){
        V light=a({0,170+24.f*j,0});float rad=s*(57+8*j);spot(light.x,H-light.y,rad,rad,0xfff9ad,(1-.09f*j)*.21f*ss(1.3f,2.81f,t));
    }
}
void redBall(T m,float t){
    T a=m.at(34*sinf(1.7f*t),253+39*sinf(t*1.42f)+118*ss(0,3.4f,t),0).rz(-.13f*sinf(1.77f*t));
    oval(a,146,180,146,0xee2140,GLASS);tube(a,{0,-168,0},{0,-195,0},4,18,0xcf1c3f);
    oval(a.at(-71,92,101).rz(-.62f),13,39,9,0xffb1ae,GLASS);sphere(a,{-42,122,83},13,WHITE);
    V p=a({0,-193,0});V local{dot(p-m.p,m.i)/dot(m.i,m.i),dot(p-m.p,m.j)/dot(m.j,m.j),0};
    bez(m,O,{74*cosf(1.63f*t),79,0},local,3.3f,0xc34944);
    sphere(m,O,16,GOLD,GLASS);
}
void brush(T m,float t){
    T a=m.at(69*sinf(2.96f*t),112+17*cosf(5.92f*t),0).rz(-.16f+.1f*cosf(2.96f*t));
    T handle=a.rz(-.41f);stick(handle,O,{0,248,0},28,0xe74a2a);stick(handle,{0,114,0},{0,241,0},30,0xff6932);sphere(handle,{0,230,28},10,WHITE);
    T head=a.ry(.16f);box(head,134,26,44,TEAL);for(int j:{-1,1})oval(head.at(j*133,0,0),25,26,44,TEAL);
    for(int j=-7;j<=7;j++)for(int k=-1;k<=1;k++){
        V p{19.f*j,-24,k*27.f};V q=p+V{j*2.f-22*cosf(2.96f*t),-84.f+5*abs(j%2),5.f*k};
        tube(head,p,q,7,10,j%2?0xfbd060:CREAM,SATIN,9);
    }
    for(int k=0;k<4;k++){float u=fract(t*.46f+.19f*k);leaf(m.at(211*u-53,10+83*sinf(PI*u),k*10+81).rz(7*u),43-21*u,k%2?LEAF:0xdd7726);}
}
void cheese(T m){
    T a=m.ry(-.14f).rx(.046f);
    V a0=a({-204,0,72}),b0=a({152,0,72}),c0=a({121,0,-119}),h=a.j*193;
    panel(a0,b0,b0+h,a0+h,0xffb618);panel(c0,b0,b0+h,c0+h,0xff9f09);panel(a0+h,b0+h,c0+h,a0+h,0xffdb3e);
    for(int i=0;i<7;i++){
        float r=14+20*randf(i*7);T hole=a.at((i<4?i*87-153:(i-4)*97-117),i<4?54:139,74);
        oval(hole,r+3,r+4,3,0xffe770);oval(hole.at(0,3,2),r,r,3,0xce6410);oval(hole.at(0,-3,4),r*.84f,r*.7f,3,0xec8718);
    }
    E(a,64,194,-26,29,3,29,0xe39113);E(a,-41,194,25,21,3,22,0xe69113);
}
void charcoal(T m,float t){
    T b=m.at(-78,76,-28).ry(.25f);box(b,102,76,97,0xef9940);
    box(b.at(0,73,0),109,10,103,0xffba45);
    stick(b,{110,76,104},{5,76,104},6,0xfff58e,LIT);stick(b,{110,76,104},{110,-65,104},6,0xfff58e,LIT);
    T a=m.at(83,138,89);box(a,114,138,4,0xfff9e4);
    float u=ss(3,5.67f,t);V p{-71+142*u,-14,13};
    stick(a,{-71,-14,12},p,6,INK);if(u>.9f)for(int j:{-1,1})stick(a,p,{28,-14+j*36.f,13},6,INK);
    T marker=a.at(p).rz(-.71f+.07f*sinf(t*2.6f));tube(marker,O,{0,132,0},8,25,0x343246,SATIN,8);
    tube(marker,{0,132,0},{0,162,0},25,22,0x584d65,SATIN,8);
}
void cave(T a,float t){
    int rock=0x837b9a;
    for(int i=-3;i<=3;i++){
        T b=a.at(i*74,134,0).rz(i*.17f);E(b,0,24,0,123,221-26*abs(i),93,tint(rock,1+.074f*i));
    }
    E(a,0,116,76,171,144,40,0x352b51);box(a.at(0,61,88),162,62,28,0x352b51);
    for(int i=0;i<=10;i++){
        float v=PI*i/10;T b=a.at(199*cosf(v),128+162*sinf(v),104).rz(v+.15f*sinf(9*v));
        oval(b,62,54,63,tint(rock,.91f+.23f*randf(51*i)));
    }
    for(int j:{-1,1}){E(a,212*j,52,99,75,88,69,rock);plant(a.at(251*j,0,138).scale(.84f),7);}
    for(int i=0;i<3;i++){
        float phase=fract((t-2.23f)*.48f-i*.21f);
        if(t>1.7f){float arc=phase*1.1f+.1f;T ring=a.at(-29-208*phase,134+23*phase,176);
            hoop(ring,33+120*arc,39+151*arc,max(.9f,6*(1-phase)),blend(0x82fff4,0xffeca4,phase),LIT,2.09f,4.19f,16);}
    }
}
void spinningTop(T m,float t){
    float q=sin(t*5.4f),s=18*t-4*sinf(1.22f*t);T a=m.rz(.13f*q).rx(.19f*cosf(4.67f*t)).ry(s);
    tube(a,O,{0,52,0},3,25,0x64352a);tube(a,{0,38,0},{0,152,0},21,158,0xe74131,SATIN,45);
    for(int i=0;i<3;i++)tube(a,{0,68.f+35*i,0},{0,79.f+35*i,0},60+42*i,73+42*i,i%2?0x0dc7b6:GOLD,SATIN,48);
    E(a,0,161,0,164,51,164,TEAL);E(a,0,181,0,144,48,144,0xffc823);E(a,0,211,0,103,34,103,RED);
    for(int i=0;i<12;i++)oval(a.ry(i*TAU/12).at(0,163,158),11,11,8,i%2?0xfff6b3:GOLD);
    tube(a,{0,219,0},{0,318,0},34,28,TEAL);E(a,0,319,0,44,23,44,RED,GLASS);
}
void rainbow(T m,float t){
    int palette[]={0xf44745,0xff861b,0xffda29,0x5cc959,0x3dddef,0x3384ed,0xa744dd};
    for(int i=0;i<7;i++){
        T a=m.at(0,0,1.3f*i);float r=268-20*i;float sweep=ss(0,2.2f,t);
        if(sweep>.01f)hoop(a,r,r,12,palette[i],LIT,.01f,PI*sweep,42);
    }
    for(int i:{-1,1})cloud(m.at(i*215,0,39).scale(.41f));
}
void sun(T a,float t){
    T m=a.at(0,0,0).rz(t*.29f);for(int i=0;i<15;i++){
        T ray=m.rz(TAU*i/15);oval(ray.at(0,203+8*sinf(t*3+i)),16,42,22,0xff9d0d,LIT);
    }
    oval(a,163,163,131,0xffc412);pairEyes(a.at(0,14,119),59,24,t,1.24f);smile(a.at(0,-32,131),52,.41f);
    for(int j:{-1,1})E(a,92*j,-31,106,24,13,9,0xff7943);
}
void object(T m,int n,float t,float activity=1){
    switch(n){
    case 4:fungus(m.rz(.019f*sinf(2.81f*t)),0xb9521b);plant(m.at(-87,0,26).scale(.48f),5);plant(m.at(69,0,53).scale(.4f),5);break;
    case 5:cottage(m,.06f+.55f*sq(max(0.f,cosf(t*1.24f))),0xde4b28);break;
    case 10:toyDuck(m,t);break;case 11:yogurt(m,t);break;
    case 14:{Pose p;p.proud=1;bublik(m,t,p);break;}
    case 16:cloud(m);for(int i:{-1,1})oval(m.at(48*i,141,0).rz(-i*.27f),43,126,48,0xfffdfa,LIT);break;
    case 18:rainbow(m,t);break;case 19:sun(m,t);break;
    case 22:torchLight(m,t);break;case 26:redBall(m,t);break;case 27:brush(m,t);break;
    case 29:cheese(m);break;case 30:charcoal(m,t);break;case 31:cave(m,t);break;case 32:spinningTop(m,t);break;case 33:apple(m);break;
    default:animal(m,n,t,activity);break;
    }
}
// Approximate envelope in object space, used for framing on the path.
struct Size{float height,width,center;};
Size sizes[]={
    {1,1,0}, {630,516,298}, {506,517,248}, {479,495,233}, {259,295,129}, {461,575,230}, {447,472,223}, {355,431,174}, {730,481,361}, {665,369,323},
    {377,397,185}, {401,320,200}, {482,461,240}, {474,533,229}, {781,529,384}, {469,509,218}, {321,479,104}, {483,493,238}, {332,653,129}, {509,510,0}, {447,467,214},
    {311,482,149}, {462,391,17}, {412,338,204}, {391,385,190}, {336,552,159}, {595,398,286}, {429,433,167}, {571,383,291}, {229,385,110}, {367,431,178}, {396,694,179}, {358,352,178}, {211,210,20}};
void basket(T m,float gateOpen=0){
    for(int i=0;i<8;i++){
        T band=m.at(0,9+i*19,0);
        tube(band,O,{0,21,0},107+i*4,109+i*4,i%2?0xb6642b:0xf1a441,SATIN,36);
    }
    for(int i=-5;i<=5;i++){
        T b=m.ry(i*.281f);stick(b,{0,13,109},{0,157,141},4,0x935127);
    }
    T rim=m.at(0,159,0).rx(PI/2);hoop(rim,141,141,14,0x944820,SATIN,0,TAU,49);
    for(int j:{-1,1}){
        T pack=m.at(j*98,85,129);oval(pack,27,39,27,0xf8c371,FELT);E(pack,0,33,0,26,16,24,0xffd891,FELT);E(pack,0,25,0,21,8,22,RED);
    }
    T patch=m.at(0,94,138);oval(patch,47,46,15,TEAL);oval(patch.at(0,0,6),41,41,15,GOLD);
    for(int i=0;i<5;i++)oval(patch.at(0,0,21).rz(i*TAU/5).at(0,12,0),8,21,6,WHITE,LIT);
    if(gateOpen>.01f){T door=m.at(-139,16,31).ry(-1.31f*gateOpen);box(door.at(-53,60,0),55,60,8,WOOD);}
}
void balloon(T m,float t){
    T cap=m.at(0,681,0).ry(.14f*sinf(.57f*t));
    // Longitudinal cloth gores (one shared lathe, divided into coloured panels).
    for(int j=0;j<14;j++){
        int c=j%2==0?0xff5050:j%4==1?0xffd044:0xfff1bb;
        for(int col=0;col<4;col++){
            float a=TAU*(j+col*.25f)/14.f,b=a+TAU/56.f;
            Vert v0,v1;
            for(int i=0;i<=28;i++){
                float f=i/28.f,lat=-1.41f+f*2.98f,yy=sinf(lat),rr=cosf(lat);
                auto pt=[&](float phi,float u)->Vert{
                    float radius=(.94f+.06f*sinf(PI*u))*304*rr*(1+.29f*yy);
                    V p=cap({sinf(phi)*radius,340*yy,cosf(phi)*radius});
                    V n=norm(cap.dir({rr*sinf(phi+(u-.5f)*.51f),yy-.16f,rr*cosf(phi+(u-.5f)*.51f)}));
                    return {p,shade(rgb(c),n,SATIN)};
                };
                Vert lo=pt(a,col*.25f),hi=pt(b,(col+1)*.25f);
                if(i){tri(v0,v1,lo);tri(lo,v1,hi);}v0=lo;v1=hi;
            }
        }
    }
    tube(m,{0,321,0},{0,378,0},76,113,TEAL,SATIN,34);
    for(int j:{-1,1})for(int k:{-1,1})stick(m,{j*114.f,149,k*68.f},{j*158.f,432,k*85.f},4.7f,0x844332);
    for(int i=-3;i<=3;i++){
        T section=cap.ry(.37f*i);bez(section,{-56,-29,307},{0,-136,303},{56,-29,307},4,0xffcd61);
        T flag=section.at(-57,-32,307);sphere(flag,O,12,GOLD);oval(flag.at(0,-26,0),12,23,11,TEAL);
    }
}
