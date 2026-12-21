#pragma once
#include "woodland.h"
void wings(T m,float up,float angle,int c,bool black){
    for(int j:{-1,1}){
        float s=j;
        T a=m.at(s*72,21,7).ry(-s*.35f).rz(s*(up-.95f+angle));
        oval(a.at(56*s,4,0),107,62,37,c,FELT);
        for(int i=0;i<6;i++){
            auto feather=a.rz(-i*s*.174f).at(s*(129-9*i),30-i*3,1);
            oval(feather,76,20,18,black?0x27384a:c,FELT);
            oval(feather.at(s*-37,4,12),68,23,22,c,FELT);
        }
        E(a,44*s,0,26,73,49,21,c,FELT);
    }
}
void bird(T base,int n,float t,float activity){
    bool stork=n==1,rooster=n==17;
    int c=stork?0xfffee8:rooster?0xe0631a:0xffd82b;
    float wave=.5f+.5f*sinf(t*3.11f);float flap=(.45f+.48f*sinf(5.33f*t))*(.44f+.56f*sq(sinf(1.3f*t)));
    float bounce=stork?1.6f:rooster?5.f:11.f;
    T m=base.at(0,activity*bounce*(1+cosf(t*7)),0).ry(.08f*sinf(t*2.5f));
    float h=stork?269:182;
    for(float s:{-1.f,1.f}){
        float lift=(stork?(s<0?100*(1-ss(2,5,t))+.27f*wave*106:0):13*max(0.f,s*sinf(9*t)))*activity;
        V foot={s*46-lift*.21f,13+lift,lift*.63f};V knee={s*46+lift*.3f,h*.44f+lift*.52f,-lift*.24f};
        stick(m,foot,knee,stork?8:13,0xf25b18);stick(m,knee,{s*48,h,0},stork?9:15,0xf4601f);
        for(int k=-1;k<=1;k++)stick(m,foot,foot+V{26.f*k,-3.f,49.f-abs(k)*13.f},stork?7:10,0xf86a16);
    }
    T trunk=m.at(0,h-9,0).ry(-.27f);
    if(rooster){
        for(int i=0;i<5;i++){
            T q=trunk.at(44,0,-47).rz(-.28f-i*.22f+wave*.1f);
            oval(q.at(0,99,-24),44,132,30,i%2?0x055951:0x008689);
            oval(q.at(-3,116,3),14,92,6,i%2?0x369779:0x31cbb5);
        }
    }
    oval(trunk,117,105,128,c,FELT);
    E(trunk,0,-13,71,87,81,63,stork?WHITE:0xffb92a,FELT);
    wings(trunk,stork?flap*1.62f:rooster?flap*1.32f:flap*.64f,-.06f,stork?WHITE:rooster?0xfa8b20:0xffcf2c,stork);
    float headY=stork?253.f:rooster?144.f:79.f;
    V crown{stork?-31.f:-18.f,headY+wave*9.f,48};
    T head=m.at(0,h-9,0).at(crown).ry((stork?-.46f:-.1f)+.15f*sinf(1.95f*t)).rz(.083f*sinf(2*t)).rx(-.137f+.066f*sinf(4*t));
    if(stork){
        bez(m.at(0,h-9,0),{0,31,45},{41,160,76},crown,41,WHITE,SATIN,13);
        E(head,0,6,0,94,87,96,WHITE,FELT);
        pairEyes(head.at(0,20,83),39,21,t,2.11f);
        T beak=head.at(0,1,83).rx(.18f);
        tube(beak,O,{0,2,233},28,3,0xfb741d,SATIN,26);
        tube(beak,{0,-11,0},{0,-7-27*sq(sinf(4.8f*t)),221},23,2,0xe44d15,SATIN,26);
        for(int i=0;i<3;i++)oval(head.at(9*i,83,0).rz(-.5f+.2f*i),7,17,8,WHITE);
    }else{
        if(rooster){
            spindle(m.at(0,h-9,0),{0,-54,74},crown+Y*45,78,71,0xffad23,FELT);
            for(int i=-1;i<2;i++)E(head,i*28,101+15*(i==0),0,29,47,30,0xf52424);
            for(float s:{-1.f,1.f})E(head,s*19,-89,95,24,37,20,0xe32b20);
        }else for(int i=-1;i<=1;i++)oval(head.at(i*17,109,0).rz(-.2f*i-.34f),13,34,10,0xffc125);
        oval(head,rooster?111:128,rooster?103:119,118,rooster?0xff9423:0xffdc33,FELT);
        pairEyes(head.at(0,10,106),47,27,t,2.98f);
        T beak=head.at(0,-28,111).rx(.21f);E(beak,0,0,19,39,17,39,0xff7c0e);
        E(beak,0,-17-10*flap,15,34,13,34,0xff7215);
        for(int i:{-1,1})E(head,74*i,-27,88,21,10,11,0xff8250);
    }
}
void hedge(T a,float t){
    float p=sinf(t*6.42f);
    for(int i=0;i<4;i++){
        T leg=a.at((i%2?86:-86)+15*p*(i%2?-1:1),33+max(0.f,8*p*(i%2?-1:1)),i<2?-65:65);
        oval(leg,42,37,45,0x793629,FELT);
    }
    T m=a.at(0,136+5.f*fabsf(p),0);
    oval(m,163,135,149,0x7e4027,FELT);
    for(int row=0;row<5;row++)for(int i=0;i<15;i++){
        float rad=.5f*PI-row*.37f;
        T pt=m.ry(i*TAU/15.f+row*.25f).rx(-rad);
        if(pt.k.z>.53f&&row>1)continue;
        int col=(i+row)%2?0x69332b:0x8f4a32;
        spindle(pt,{0,0,72},{0,38.f,223-33*randf(i*61+row)},31,34,col,FELT);
        tube(pt,{0,28,161},{0,47,226-33*randf(i*61+row)},23,4,col,SATIN,10);
    }
    T f=m.at(-20,-8,74).ry(-.20f+.091f*p).rx(-.087f+.04f*p);
    E(f,0,15,0,135,116,112,0xf5b67f,FELT);
    for(float s:{-1.f,1.f})E(f,107*s,67,14,34,32,22,0xe59564);
    pairEyes(f.at(0,22,101),53,25,t,3.12f);
    E(f,0,-22,92,55,43,87,0xffd496);
    buttonNose(f.at(0,-6+2*sinf(11*t),171),28,INK);
    smile(f.at(1,-45,162),21,.3f);
}
void tallFriend(T base,float t){
    int gold=0xffbb37,c=0xb85821;
    T m=base.ry(.043f*sinf(t));
    for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
        T k=m.at(73*x,0,47*z);tube(k,{0,21,0},{0,204,0},19,31,gold);
        oval(k.at(0,25,0),32,25,34,CHOC);E(k,0,94,15,16,19,12,c);
    }
    E(m,0,205,0,132,91,94,gold,FELT);
    for(int i=0;i<6;i++)E(m,41*(i-2),193+35*(i%2),87-abs(i-2)*9,20,21,9,c);
    float angle=.53f*sq(max(0.f,cosf(t*1.08f)))+.07f*sinf(t*2);
    T neck=m.at(-39,232,12).rz(angle+.049f);
    tube(neck,O,{0,324,0},52,37,gold,SATIN,29);
    for(int i=0;i<7;i++){
        T spot=neck.at(0,37.f+39*i,0).ry((i%2?1:-1)*.43f);
        oval(spot.at(0,0,48-i*2),17,17,6,c);E(neck,46-i*1.8f,42+39*i,-14,19,25,22,c,FELT);
    }
    T f=neck.at(0,334,0).rz(-angle*.29f).ry(-.19f+.14f*sinf(t*2)).rx(-.092f+.051f*sinf(t));
    for(float s:{-1.f,1.f}){
        T ear=f.at(84*s,58,0).rz(-s*.94f);oval(ear.at(0,31,0),23,55,24,gold);E(ear,0,42,11,16,36,16,0xf18157);
        stick(f,{46*s,69,0},{51*s,132,0},12,gold);sphere(f,{51*s,133,0},21,c,FELT);
    }
    oval(f,107,108,96,gold,FELT);pairEyes(f.at(0,13,87),43,23,t,.72f);
    E(f,0,-42,73,93,60,73,0xffca83);
    for(float j:{-1.f,1.f})E(f,37*j,-29,137,9,11,6,CHOC);
    smile(f.at(0,-59,146),34,.44f+.32f*sinf(7*t));
}
void rhino(T a,float t){
    int c=0x879abc;
    for(float s:{-1.f,1.f})for(float q:{-1.f,1.f}){
        T m=a.at(s*108,0,q*78);tube(m,{0,30,0},{0,161,0},42,57,c);E(m,0,35,0,45,35,48,c);
        for(int i=-1;i<=1;i++)E(m,i*21,16,37-abs(i)*3,12,13,13,0xffedcf);
    }
    E(a,23,169,0,212,137,146,c,FELT);
    T f=a.at(-66,235+9*sinf(t*2.65f),77).ry(-.43f+.15f*sinf(t*1.87f)).rx(-.02f+.1f*sinf(2.31f*t));
    for(int s:{-1,1}){
        T e=f.at(93*s,88,0).rz(-.48f*s+.1f*sinf(t*4));oval(e,39,67,31,c);E(e,0,13,13,26,49,23,0xd97a83);
    }
    oval(f,161,134,134,c);pairEyes(f.at(0,26,115),67,28,t,.93f);
    T q=f.at(0,-57,116);E(q,0,0,0,124,80,99,0x9cabc7);
    tube(q,{0,39,51},{0,145,119},40,3,0xffe5a8,SATIN,24);
    for(int s:{-1,1})E(q,48*s,-11,90,13,16,7,0x493c57);
    smile(q.at(0,-41,96),47,.25f);
    float rise=1-ss(0,3.8f,t)+ss(8,10,t);butterfly(q.at(13+rise*169,167+rise*87+11*sinf(t*2),125).scale(.67f),t);
}
void spiral(T m,float x,float y,float z,float radius,float loops,int dark){
    V old{x,y,z};for(int i=1;i<62;i++){
        float t=i/61.f;V pt={x+radius*t*cosf(t*TAU*loops),y+radius*t*sinf(t*TAU*loops),z-30*t*t};stick(m,old,pt,4+4*t,dark);old=pt;
    }
}
void slowFriend(T m,int n,float t){
    bool snail=n==21;float s=sinf(t*3);int c=snail?0xffb55a:0x8fcf57;
    T body=m.at(17,113+6*s,0).rz(.038f*s);
    if(snail){
        E(m,0,32,0,219+7*s,33,82,c);
        T shell=body.at(35,53,0);oval(shell,135,144,85,0xd55726);E(shell,0,0,22,119,128,69,0xf28034);
        spiral(shell,0,0,96,103,2.2f,0xffda6a);
        T neck=m.at(-140,33,5).rz(.081f*s);E(neck,0,56,0,38,82,49,c);
        T f=neck.at(-1,106,9).ry(-.19f);oval(f,67,63,61,c);
        for(float a:{-1.f,1.f}){
            V pt{45*a+11*s,93+8*s*a,10};stick(f,{28*a,33,0},pt,8,c);sphere(f,pt,25,c);
            eyespot(f.at(pt).at(0,0,20),20,blink(t,.28f),-.2f);
        }
        smile(f.at(0,-10,64),27,.33f);
    }else{
        for(int j=0;j<4;j++){
            float sign=j%2?-1:1;T foot=m.at(sign*119,49,86*(j<2?-1:1)).rz(.44f*sinf(5*t+j*PI*.68f));
            oval(foot,42,61,49,c);for(int i=-1;i<=1;i++)E(foot,i*19,-34,26,9,12,14,0xffedb0);
        }
        oval(body,171,122,129,0x288054);
        for(int i=-2;i<=2;i++){
            T plate=body.ry(i*.61f).rx(-.41f);E(plate,0,0,121,44,57,9,i%2?0x87bb38:0x67a83b);
            oval(plate.at(0,1,125),32,39,9,i%2?0xadd14a:0x88c140);
        }
        E(body,0,-20,0,186,29,137,0xffc955);
        T f=m.at(-171-19*s,148+8*s,57).ry(-.16f+.12f*s);oval(f,86,88,79,c);
        pairEyes(f.at(0,16,72),36,19,t,3);
        smile(f.at(0,-23,78),31,.26f);
        for(float j:{-1.f,1.f})sphere(f,{12*j,-3,79},3,0x3a693e);
        T spool=body.at(6,139,0);tube(spool,O,{0,70,0},47,47,0xe13f55);
        for(int i:{0,1})tube(spool,{0,i*70.f,0},{0,i*70.f+9,0},57,57,WOODL);
        bez(spool,{0,49,45},{91,121,52},{161,-80,35},4,0xff5a52);
    }
}
void animal(T m,int n,float t,float activity=1){
    switch(n){
    case 1:case 17:case 24:bird(m,n,t,activity);break;
    case 7:hedge(m,t);break;case 8:tallFriend(m,t);break;case 15:rhino(m,t);break;
    case 21:case 25:slowFriend(m,n,t);break;
    default:woodland(m,n,t,activity);break;
    }
}
