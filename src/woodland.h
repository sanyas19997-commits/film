#pragma once
#include "bublik.h"
#include "scenery.h"
const int PAW=0xffdda0,CHOC=0x643526;
float pulse(float t,int id=0){return .5f+.5f*sinf(3.31f*t+id);}
void buttonNose(T m,float r,int c){oval(m,r,r*.69f,r*.63f,c,GLASS);sphere(m,{-r*.27f,r*.26f,r*.53f},.13f*r,0xffddbd);}
void pairEyes(T m,float separation,float size,float t,float offset,float turn=-.35f,int iris=0x97522d){
    for(float j:{-1.f,1.f})eyespot(m.at(separation*j,0,0).ry(.29f*j),size,blink(t,offset),turn,0,iris);
}
void butterfly(T m,float t,int c=0xff6949){
    T b=m.rz(.46f*sinf(t*3.22f));
    oval(b,5,25,6,0x4e3755);
    for(float sign:{-1.f,1.f}){
        T a=b.ry(sign*(.65f+.82f*sinf(22*t)));
        T wing=a.at(sign*26,13,0).rz(-sign*.62f);oval(wing,21,36,5,c);
        E(wing,0,9,3,14,18,4,GOLD);E(wing,0,15,4,8,8,4,WHITE);
        E(a,16*sign,-17,0,17,18,6,0xff4364);E(a,19*sign,-17,3,8,9,4,0xffad40);
        stick(b,{sign,17,1},{sign*11,30,1},1.4f,INK);sphere(b,{sign*11,30,1},2.5f,INK);
    }
}
void longTail(T m,int type,float t,int coat){
    bool fox=type==13, tabby=type==12, raccoon=type==6, tiger=type==20;
    float radius=tiger?17:tabby?21:42;
    V last{};int pieces=24;
    for(int j=0;j<=pieces;j++){
        float f=float(j)/pieces;
        V next{f*211+47*sinf(f*PI*.9f)+20*sinf(4*t)*f, 4+192*f*f+f*36*cosf(t*2.31f),-35*f};
        if(tabby||tiger)next.x-=f*f*f*82;
        float rad=radius*(1+(.24f*sinf(f*PI*1.45f)))*(tabby||tiger?1:1+.52f*sinf(PI*f));
        int c=(tiger||raccoon)?(j/4%2?coat:0x453340):fox?(j>=17?0xfff0cf:coat):tabby?(j/5%2?coat:0xb75824):j>17?0x465170:coat;
        if(j){tube(m,last,next,rad,rad,c,FELT,11,false);sphere(m,next,rad,c,FELT);}
        last=next;
    }
}
void nut(T a){
    oval(a,35,41,36,0xd6822e);E(a,0,21,0,43,19,43,0x753819);stick(a,{0,34,0},{12,54,0},5,0x61341f);
    for(int i=0;i<6;i++){T rib=a.ry(i*.55f-1.45f).at(0,-3,34);oval(rib,2,22,3,0xf7bb5b);}
    leaf(a.at(0,39,4),30,LEAF,-1.04f);
}
void carrot(T m){
    T a=m.rz(-.4f);tube(a,{0,-71,0},{0,62,0},5,31,0xff7614);E(a,0,63,0,31,18,31,0xfe7718);
    for(int i=-1;i<=1;i++)leaf(a.at(0,62,0),65-8*abs(i),i?0x65bf2c:0x469329,i*.46f);
    for(int i=0;i<3;i++)stick(a,{-10.f,-15.f+25*i,14.f+5*i},{7,-16.f+25*i,16.f+5*i},2,0xc64910);
}
void woodland(T base,int animal,float t,float activity=1){
    bool squirrel=animal==2,wolf=animal==3,raccoon=animal==6,hare=animal==9||animal==28,fox=animal==13,cat=animal==12,tiger=animal==20,hamster=animal==23;
    int c=squirrel?0xeb6c20:wolf?0x7685a4:raccoon?0x9494a1:hare?0xd9e2e3:fox?0xee5e15:cat?0xffa140:tiger?0xf28c17:0xe2964a;
    int tip=wolf?0x465377:raccoon?0x48394a:tiger?0x43232a:cat?0xc35224:fox?0x6d332b:0xb94421;
    int cream=hare||raccoon||wolf?0xfffbec:0xffe6af;
    float beat=t*3.32f+animal,breath=4*sinf(beat);float hop=hare&&animal!=28?sq(max(0.f,sinf(3.29f*t)))*62*activity:0;
    float sit=animal==28?ss(.84f,2.08f,t):0;
    T m=base.at(0,hop+breath*.62f,0).ry(.081f*sinf(t*1.64f));
    T body=m.at(0,127+breath*.4f-sit*23,0).rz(.034f*sinf(beat*.52f));
    if(hare)sphere(body,{91,-31,-58},48,0xfffdf4,FELT);
    else if(squirrel){
        T tail=body.at(95,-51,-68).rz(-.46f+.13f*sinf(t*2.3f));
        oval(tail.at(-13,96,0).rz(-.39f),77,136,70,0xce5420,FELT);
        T end=tail.at(-13,179,0).rz(.68f);oval(end,89,128,94,c,FELT);E(end,14,64,1,72,76,73,0xffb044,FELT);E(end,-15,24,74,33,68,19,0xffab3f,FELT);
    }else if(!hamster)longTail(body.at(21,-71,-85),animal,t,c);
    float arch=cat?bell(fract(t/7.f),.5f,.13f)*activity:0;
    oval(body,hamster?121:105,131+arch*24,102,c,FELT);
    E(body,0,-9,54,84,111,59,cream,FELT);
    for(int j:{-1,1}){
        float s=j;
        T leg=m.at(s*75,40+7*sinf(t*4.f+s),1);
        oval(leg,48,61,51,c,FELT);oval(leg.at(0,-13,37).ry(.21f*s),47,32,64,fox?tip:cream,FELT);
        bool eats=squirrel||hamster||animal==28;
        float lift=eats?.99f:cat?arch:.45f*sq(max(0.f,sinf(t*2+s)))+.12f;
        V arm{s*81,26,44};V paw{s*(85-38*lift),-63+79*lift+12*sinf(t*4+s)*lift,80+48*lift};
        spindle(body,arm+(arm-paw)*.27f,paw+(paw-arm)*.19f,33,32,c,FELT);
        sphere(body,paw,32,fox||raccoon?tip:cream,FELT);
    }
    if(squirrel)nut(body.at(0,22+8*sinf(4*t),131).rz(.21f*sinf(3*t)));
    if(hamster)oval(body.at(5,30+18*sinf(t*3.1f),145).rz(.46f),14,29,10,0x664035);
    T head=body.at(0,(hamster?121:162)+breath+26*arch,19).ry(.13f*sinf(t*1.53f+.73f)).rz(.086f*sinf(2.04f*t)).rx(-.113f+.06f*cosf(2.78f*t));
    for(int j:{-1,1}){
        float s=j;T ear=head.at(s*90,90,0).rz(-s*(.38f+.107f*sinf(t*3.11f+s)));
        if(hare){
            ear=head.at(s*53,85,-13).rz(-s*(.21f+.144f*sinf(t*4.24f+s)));
            oval(ear.at(0,76,0),38,116,32,c,FELT);E(ear,0,73,13,24,93,25,0xff969e);
        }else if(raccoon||hamster||tiger){
            oval(ear,48,51,31,tiger?tip:c,FELT);
            E(ear,0,7,13,39,38,22,raccoon?WHITE:0xfdb87c);E(ear,0,4,19,29,28,22,raccoon?tip:0xe97764);
        }else{
            float ht=squirrel?95.f:75.f;
            tube(ear,{0,-27,0},{0,ht,0},55,8,wolf||fox?tip:c,SATIN,19);sphere(ear,{0,ht,0},8,wolf||fox?tip:c);
            tube(ear,{0,-12,22},{0,.77f*ht,8},33,3,fox?0xffd6a6:0xfa997d,SATIN,17);
            if(squirrel)spindle(ear,{-7,42,0},{17,118,0},13,11,tip,FELT);
        }
    }
    oval(head,146,130,133,c,FELT);
    if(fox||wolf){
        for(int j:{-1,1}){
            T whisk=head.at(103*j,-50,35);oval(whisk.rz(j*.21f),59,48,58,cream,FELT);
            for(int k=0;k<2;k++)spindle(whisk,{0,0,8},{j*78.f,25.f-k*27,21},18,22,cream,FELT);
        }
    }
    if(hamster){
        for(int j:{-1,1}){float grow=pulse(t)*13;E(head,j*92,-52,55,55+grow,53+grow,58+grow,cream,FELT);}
    }
    if(wolf||raccoon||fox){
        for(int j:{-1,1}){
            T patch=head.at(j*71,0,94).ry(j*.47f).rz(-.3f*j);
            oval(patch,67,51,22,cream,FELT);
            if(raccoon)oval(patch.at(4*j,-2,8),64,43,22,tip,FELT);
        }
        E(head,0,21,112,26,65,21,cream,FELT);
    }
    if(tiger||cat){
        for(int k=-1;k<=1;k++)oval(head.at(k*34,100-abs(k)*5,67).ry(k*.17f).rx(-.80f),12,49-abs(k)*14,11,tip,FELT);
        for(int j:{-1,1})for(int k=0;k<3;k++)oval(head.at(j*124,24-24*k,66).ry(.94f*j).rz((k-1)*.3f*j),39,7,11,tip,FELT);
    }
    for(int j:{-1,1}){
        float s=j;
        T eye=head.at(s*57,4,raccoon?129:wolf||fox?121:122).ry(s*.38f);
        eyespot(eye,29,blink(t,.23f*animal)*(1-.94f*arch),-.4f,0,cat?0x439f66:wolf?0x3171ac:0x994b25);
        oval(head.at(s*63,55,108).ry(s*.4f).rx(-.3f).rz(s*.09f),20,5,6,tip);
        E(head,s*87,-34,105,17,8,8,0xff9982,FELT);
    }
    T muzzle=head.at(0,-41,118+(wolf||fox?16:0)).rx(.073f);
    for(int j:{-1,1})E(muzzle,27*j,0,0,47,41,43,cream,FELT);
    E(muzzle,0,-15,-3,59,41,41,cream,FELT);
    buttonNose(muzzle.at(0,9,41),hare||hamster?15:23,hare||cat||hamster?0xd76064:0x322335);
    stick(muzzle,{0,0,45},{0,-13,45},2,CHOC);
    smile(muzzle.at(0,-14,46),26,.23f+.15f*sinf(beat)+(animal==28?.32f*sinf(11*t):0));
    if(hare||squirrel)for(int j:{-1,1})box(muzzle.at(5*j,-17,49),4,6,2,WHITE);
    if(cat||tiger||hare)for(int j:{-1,1})for(int k=0;k<3;k++){
        stick(muzzle,{54.f*j,-9.f*k,35.f},{j*140.f,24.f-27.f*k,10.f},1.4f,CHOC);
    }
    if(animal==28){float a=1-.86f*ss(2.6f,4.61f,t);if(t>6)t=2.35f+2.7f*fract((t-6)/5.72f);a=1-.86f*ss(2.6f,4.61f,t);carrot(body.at(2,54+20*sinf(7*t),184).scale(.21f+.66f*a));}
}
