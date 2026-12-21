// Character rig: all poses use the same geometry, colors, and facial controls.
#pragma once
#include "gem.h"
const int FUR=0xbf672f, HONEY=0xdd8542, EAR=0x86422c, MUZZLE=0xffce8a;
const int TEAL=0x00ac9c, TEALD=0x087779;
struct Pose{
    float mouth=0,walk=0,look=0,lookY=0,point=0,wave=0,cheer=0,lean=0,tilt=0,proud=0,listen=0,hold=0;
};
float blink(float t,float shift=0){
    float u=fract((t+shift+.72f)/4.31f)*4.31f;
    return min(1.f-ss(0,.12f,.12f-fabsf(u-1.23f)),1.f-ss(0,.103f,.103f-fabsf(u-3.88f))*.97f);
}
void eyespot(T a,float size,float wide,float turn=0,float up=0,int iris=0x9f511d,bool slim=false){
    T e=a.scale(size);
    float w=slim?.77f:.82f;
    if(wide<.15f){
        bez(e,{-w,-.025f,.02f},{0,.4f,.19f},{w,-.025f,.02f},.114f,0x2a1922,SATIN,9);return;
    }
    oval(e,w*1.16f,1.12f*wide,.308f*wide,0x4f261e);
    oval(e.at(0,-.036f,.088f*wide),w*1.108f,1.04f*wide,.36f*wide,0xfffbed);
    T o=e.at(turn*.161f,wide*(.043f+.077f*up),.295f*wide);
    oval(o,w*.96f,.95f*wide,.43f*wide,0x211723);
    oval(o.at(0,-.05f*wide,.124f*wide),w*.854f,.84f*wide,.37f*wide,iris);
    oval(o.at(0,.085f*wide,.222f*wide),w*.75f,.701f*wide,.393f*wide,0x171320,GLASS);
    sphere(o,{-.202f,.412f*wide,.544f*wide},.202f*wide,0xfffffa,LIT);
    sphere(o,{.234f,-.277f*wide,.569f*wide},.094f*wide,0xfffaee,LIT);
}
void smile(T a,float width,float opening,int lip=0x542025){
    T m=a.scale(width);float h=.08f+.47f*opening;
    // A curved upper lip and deep curved lower lip with tongue.
    if(opening>.07f){
        for(int i=0;i<20;i++){
            float x0=-1+i*.1f,x1=x0+.1f;
            auto pt=[&](float x,float height){return m({x,.195f*x*x-height*(1-x*x),.061f*(1-x*x)});};
            panel(pt(x0,0),pt(x1,0),pt(x1,h),pt(x0,h),0x42152b,FLAT);
            if(x0>=-.61f&&x1<=.61f){
                auto tongue=[&](float x){return m({x,.195f*x*x-h*(1-x*x)+max(0.f,1-x*x/.36f)*h*.47f,.09f*(1-x*x)});};
                panel(tongue(x0),tongue(x1),pt(x1,h)+m.k*.01f,pt(x0,h)+m.k*.01f,0xff6676,FLAT);
            }
        }
    }
    bez(m,{-1,.195f,0},{0,-.195f,.123f},{1,.195f,0},.073f,lip,FLAT,13);
    bez(m,{-1,.195f,0},{0,-.195f-2*h,.123f},{1,.195f,0},.063f,lip,FLAT,14);
    for(float sign:{-1.f,1.f})sphere(m,{sign,.198f,0},.084f,lip,FLAT);
}
void bublik(T root,float t,const Pose& p){
    float swing=sinf(t*9.15f),step=p.walk*swing;
    float hop=p.cheer*(.5f-.5f*cosf(7*t))*(.5f-.5f*cosf(7*t));
    float bounce=p.walk*(1-cosf(18.3f*t))*6+hop*17.f+2.f*sinf(3.2f*t);
    float lean=p.lean;
    T hip=root.at(9*step+lean*28,165+bounce-lean*29,0).ry(.25f*p.look+.28f*p.walk-.077f*step).rz(.023f*sinf(2.32f*t)-.14f*lean);
    for(int sign:{-1,1}){
        float s=sign,k=step*s;
        V foot{s*80+k*37,43+max(0.f,k*48)+hop*17,k*42+21};
        T boot=root.at(foot).ry(s*.23f+p.look*.23f).rx(-.24f*k);
        V knee{s*74+step*22,111+max(0.f,42*k)-lean*15,20+k*29+18*lean};
        oval(root.at(knee).rx(-.3f*k),62,94,63,tint(FUR,.93),FELT);
        oval(boot,77,48,96,HONEY,FELT);
        E(boot,0,-14,8,77,34,93,0xaf552d,FELT);
        E(boot,0,-27,9,72,21,88,0x89432b,FELT);
        for(int j=-1;j<=1;j++)E(boot,j*28,10,73-5*abs(j),20,22,24,0xe6985c,FELT);
    }
    // Pear silhouette, belly and cuffs.
    T torso=hip.at(0,86,-4).rx(lean*.13f);
    oval(torso,151+2.4f*sinf(t*2.87f),175,133,FUR,FELT);
    E(torso,0,-17,58,123,136,84,0xf5b468,FELT);
    E(torso,0,-11,79,112,122,66,MUZZLE,FELT);
    for(int j:{-1,1}){
        float s=j;
        float point=(j==1?p.point:0),wav=(j<0?p.wave:0);
        float lift=max({point,wav,p.cheer,p.proud,p.listen,p.hold});
        V shoulder{s*108,84,2};
        V wrist={s*171-step*s*60, -53+8*cosf(2.55f*t+s)+23*fabsf(step),61-step*s*100};
        V elbow={s*157,13,19-step*s*58};
        auto move=[&](V target,V e,float a){wrist=wrist*(1-a)+target*a;elbow=elbow*(1-a)+e*a;};
        move({s*295,94+14*sinf(t*2.2f)+p.lookY*51,94},{s*200,59,22},point);
        move({s*(241+40*sinf(7*t)),210+14*cosf(7*t),110},{s*204,110,41},wav);
        move({s*226,207+15*cosf(7*t),142},{s*195,110,74},p.cheer);
        move({s*56,30,154},{s*141,11,106},p.proud);
        move({s*145,211,171},{s*172,113,114},p.listen);
        move({s*81,83,193},{s*151,37,119},p.hold);
        spindle(torso,shoulder+(shoulder-elbow)*.44f,elbow+(elbow-shoulder)*.53f,54,55,FUR,FELT);
        sphere(torso,elbow,47,FUR,FELT);
        spindle(torso,elbow+(elbow-wrist)*.45f,wrist+(wrist-elbow)*.39f,49,49,0xcf7336,FELT);
        T paw=torso.at(wrist).rz(-s*.29f+wav*.47f*sinf(7*t));
        oval(paw,54,60,54,HONEY,FELT);
        if(wav+p.cheer>.32f){
            E(paw,0,-4,42,32,28,14,0x8b4332);
            for(int f=-1;f<=1;f++)E(paw,f*20,27-abs(f)*4,43-abs(f)*4,9.5f,12,9,0x8e4635);
        }
        E(paw,-s*38,14,18,23,30,25,0xe08b47,FELT);
        if(point>.04f)oval(paw.at(42*point,10,0).rz(.39f),22+24*point,22,22,HONEY,FELT);
    }
    // Mint scarf and a gold pendant: same shape in all shots.
    T scarf=torso.at(0,121,1).rz(-.067f);
    oval(scarf.at(0,-14,1),162,54,155,TEALD);
    oval(scarf.at(0,0,0),165,53,162,TEAL);
    oval(scarf.at(0,10,4).rz(.21f),164,46,163,0x13c9b5);
    T knot=scarf.at(-114,-28,109);
    oval(knot.at(-13,-47,0).rz(-.47f+.07f*sinf(4*t)),27,65,21,0x058686);
    oval(knot.at(-37,-23,8).rz(-.93f+.11f*sinf(3*t)),23,61,21,TEAL);
    sphere(knot,O,34,0x14c6aa);
    T medal=scarf.at(4,-45,158).rx(-.10f);
    oval(medal,29,29,10,0xe67813,GLASS);
    oval(medal.at(0,1,5),26,26,10,0xffc634,GLASS);
    for(int i=0;i<5;i++){T star=medal.at(0,1,15).rz(i*TAU/5);oval(star.at(0,5),5,11,3,0xfff593,LIT);}
    // Head rotation moves ears, eyes, muzzle and mouth as one unit.
    float turn=p.look*.49f+.055f*sinf(t*1.48f)+p.walk*.33f;
    float nod=.028f*sinf(3.37f*t)-p.lookY*.18f+.083f*lean+.038f*p.mouth;
    T head=torso.at(0,307-13*lean+3.7f*sinf(2.71f*t),23+54*lean).ry(turn).rx(nod-.105f).rz(p.tilt+.037f*sinf(1.97f*t));
    for(int j:{-1,1}){
        float s=j;T ear=head.at(s*162,128,-5).rz(-.52f*s);
        oval(ear,78,85,52,tint(FUR,.87f),FELT);
        E(ear,0,3,17,76,80,45,HONEY,FELT);
        E(ear,0,6,37,54,57,31,EAR,FELT);
        E(ear,0,3,40,47,49,30,0xe68363,FELT);
        E(ear,0,-14,42,40,38,28,0xfaab76,FELT);
    }
    E(head,0,-3,0,227,197,183,0xd17a38,FELT);
    for(int i=-1;i<=1;i++){
        float a=i*.21f+.41f;
        T tuft=head.at(i*36,177-7*abs(i),40-11*i).rz(a);
        oval(tuft,33,32-abs(i)*4,41,HONEY,FELT);
        oval(tuft.at(-13,12,3).rz(.81f),18,31,23,tint(HONEY,1.06f),FELT);
    }
    float open=blink(t);
    for(int i:{-1,1}){
        float s=i;
        T eye=head.at(s*87,8,164).ry(.315f*s);
        eyespot(eye,42,open,p.look*.92f,p.lookY*.7f,0x9b501e);
        oval(head.at(s*90,80+7*sinf(t*2.04f)+p.lean*9+p.mouth*4,152).ry(s*.35f).rx(-.31f).rz(-.12f*s+.065f*sinf(t*2.39f)),31,10.5f,12,0x63321d,FELT);
        T cheek=head.at(s*143,-55,135).ry(.68f*s).rx(.19f);
        oval(cheek,39,18,9,0xef9165,FELT);
        for(int k=-1;k<=1;k++)sphere(cheek,{15.f*k,5.f*(1-abs(k)),9},3.8f,0xffc68f);
    }
    // Soft honey snout with arched smile and a moving tongue.
    T snout=head.at(0,-67,158).rx(.075f);
    oval(snout,115,83,66,0xffcc88,FELT);
    E(snout,0,2,11,108,75,60,0xffda9f,FELT);
    T nose=snout.at(0,28,66);
    E(nose,0,4,0,47,30,32,0x482426,GLASS);
    E(nose,0,-7,4,35,26,27,0x492727,GLASS);
    E(nose,-12,14,25,13,6,5,0xbf8270,SATIN);
    stick(snout,{0,1,71},{0,-23,72},3.5f,0x603025,FLAT);
    smile(snout.at(0,-24,73),51,p.mouth);
}
