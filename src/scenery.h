#pragma once
#include "gem.h"
const int BRICK=0xb63a34,COPPER=0xe67842,WOODL=0xe9974f,WOODS=0x8f492e,BARK=0x754231;
void clearstrip(float x,float y,float w,float h){
    for(int j=max(0,int(y-h));j<min(H,int(y+h));j++)fill(depth+j*W+max(0,int(x-w)),depth+j*W+min(W,int(x+w)),-100000.f);
}
void leaf(T m,float length,int color,float angle=0){
    T a=m.rz(angle);V s{0,length,0};oval(a.at(s*.5f),length*.237f,length*.52f,length*.117f,color);
    if(length>42)spindle(a,{0,0,length*.049f},{0,length*.92f,length*.1f},length*.017f,length*.025f,tint(color,1.33f));
}
void plant(T m,int n,int c=LEAF){
    for(int i=0;i<n;i++){
        float u=(float(i)+.5f)/n;
        T tip=m.ry(.6f*cosf(i*5.71f)).rx(.2f*sinf(7*i));
        leaf(tip,66.f+53*randf(i+694),tint(c,1+.3f*sinf(i*4.29f)),2.66f*u-1.33f);
    }
}
void flower(T m,float t,int col,int petals=6){
    V tip={13*sinf(t),103+4*sinf(t*2),0};stick(m,O,tip,3,0x619c39);
    leaf(m.at(0,22,1),46,0x8fcd44,.97f);leaf(m.at(4,40,2),36,0x65ac33,-1.03f);
    T f=m.at(tip).rx(-.56f).rz(.23f*sinf(t));
    for(int i=0;i<petals;i++)oval(f.rz(TAU*i/petals).at(0,16,0).rx(.14f),10,16,7,col);
    sphere(f,{0,0,6},12.f,0xffb217);
}
void fungus(T m,int cap,bool fantasy=false){
    T st=m.rz(-.066f);E(st,0,74,0,58,88,57,0xffdaa1);
    E(st,0,41,0,61,50,59,0xfbe6b4);
    T a=st.at(0,135,0).rz(.056f);oval(a,123,38,119,0xffb364);
    for(int i=0;i<24;i++)oval(a.ry(i*TAU/24.f).at(0,-25,78),2.7f,7,34,0xfbc486);
    oval(a.at(0,29,0),133,54,128,cap);
    E(a,0,50,0,119,64,118,cap);E(a,-12,78,0,94,43,94,tint(cap,1.1f));
    if(fantasy)for(int i=0;i<11;i++){
        float angle=2.42f*i,r=43+24*(i%3);sphere(a,{r*cosf(angle),111-.0035f*r*r,r*sinf(angle)},12,0xfff1c3);
    }
}
void apple(T m){
    for(int j:{-1,1})E(m,26*j,1,0,74,81,81,0xe82e34,GLASS);
    E(m,0,-9,2,91,72,80,0xf42e3c,GLASS);
    bez(m,{0,52,0},{0,88,0},{18,116,-6},7,COCOA);
    leaf(m.at(6,85,0).rx(-.27f),73,0x58b42e,1.14f);
    E(m,-53,39,67,11,20,6,0xffc692,GLASS);
}
void cloud(T m,int c=0xfffdfa){
    E(m,0,0,0,225,48,81,c,LIT);
    for(int i=-3;i<4;i++){
        float r=(1-abs(i)*.19f)*(95+26*randf(992+i));E(m,i*58,r*.4f,3+i*7,r*1.15f,r,r,c,LIT);
    }
}
void windowpane(T m,float s=1){
    T f=m.scale(s);oval(f,55,55,11,WOODS);
    oval(f.at(0,0,7),47,47,11,0xffc446,LIT);oval(f.at(0,5,9),43,40,11,0xffdf78,GLASS);
    stick(f,{-43,0,21},{43,0,21},5,WOOD);stick(f,{0,-43,21},{0,43,21},5,WOOD);
    hoop(f.at(0,0,11),50,50,6,0xffdc94);
}
void cottage(T m,float door,int roof=0xcf3d36,bool large=false){
    // Hexagonal plaster cottage with planks, glazed windows, curved tiled roof and chimney.
    T house=m;
    box(house.at(0,116,0),207,113,132,0xffcb78);
    box(house.at(0,19,0),217,21,140,0xa56845);
    box(house.at(0,39,0),219,6,142,0xe89443);
    for(int j:{-1,1}){
        T wing=house.at(j*193,120,123);
        oval(wing,24,138,24,WOODL);
        for(int k=0;k<10;k++)E(wing,0,-102+22*k,0,26,8,26,WOOD);
        T window=house.at(j*124,145,139);windowpane(window,.89f);
        box(window.at(0,-54,9),55,9,19,WOODL);
        for(int i=-2;i<=2;i++){
            T bush=window.at(i*17.f,-49,17);sphere(bush,{0,1,2},13,LEAF);
            sphere(bush,{0,7,6},8.f,i%2?0xff4851:0xffaf12);
        }
    }
    T front=house.at(0,12,137);
    box(front.at(0,68,0),69,68,9,0x592929);E(front,0,135,0,69,69,11,0x592929);
    hoop(front.at(0,135,8),67,67,8,WOOD, SATIN,0,PI,26);
    T plank=front.at(-63,0,13).ry(-door*1.52f).at(63,0,0);
    int pc=0x198e81;box(plank.at(0,69,0),62,65,7,pc);E(plank,0,130,0,62,63,10,pc);
    for(int i=-2;i<=2;i++)box(plank.at(i*22.f,78,8),1.5f,75,1,0x2b6f63);
    windowpane(plank.at(0,131,8),.48f);sphere(plank,{41,75,16},9,GOLD,GLASS);
    for(int k=0;k<3;k++)box(front.at(0,6-k*7,8+k*23),80+6*k,5,18,k==2?WOODS:WOODL);
    // Bent roof, staggered courses of soft terracotta tiles.
    T top=house.at(0,229,1);
    tube(top,{0,-3,0},{0,183,0},286,35,tint(roof,.86f),SATIN,48);
    for(int k=0;k<5;k++){
        float radius=265-43*k;
        tube(top,{0,36.f*k,0},{0,36.f*k+45,0},radius+7,radius-60,tint(roof,1+.045f*k),SATIN,48);
        int count=38-4*k;
        for(int i=0;i<count;i++){
            float a=TAU*(i+.49f*(k%2))/count;
            if(cosf(a)<-.26f)continue;
            T piece=top.ry(a).at(0,36*k+7,radius-6).rx(-.96f);
            oval(piece,PI*radius/count+4.5f,43,13,blend(roof,0xffb051,.26f*randf(89*k+i)));
        }
    }
    E(top,0,182,0,69,32,69,roof);sphere(top,{0,210,0},21,0xfba125,GLASS);
    T dormer=top.at(0,37,200);windowpane(dormer,.79f);
    hoop(dormer.at(0,0,14),47,48,9,0xffda94,SATIN,0,PI);
    T chimney=top.at(139,98,-68);box(chimney,29,79,29,BRICK);
    for(int i=0;i<6;i++)box(chimney.at(0,i*21-51),31,3,30,0xffac6b);
    box(chimney.at(0,84),39,13,39,BRICK);
    if(large)for(int j:{-1,1})plant(front.at(j*201,0,69).scale(.86f),7);
}
void gate(T m,float open){
    for(int k:{-1,1}){
        float s=k;
        T a=m.at(218*s,0,0);
        for(int y:{38,103})box(a.at(s*114,y),130,11,11,0xc57443);
        for(int i=1;i<=4;i++){
            T post=a.at(53*i*s,72,16);box(post,20,73,12,0xfac47d);E(post,0,71,0,20,18,12,0xfac47d);
        }
        box(a.at(0,94,5),24,92,23,WOOD);sphere(a,{0,192,6},30,GOLD);
        T g=a.at(-s*24,5,1).ry(open*s*1.53f);
        for(int y:{34,99})box(g.at(-s*94,y,8),95,12,10,0xb96538);
        for(int i=0;i<4;i++){
            T post=g.at(-s*(24+47*i),72+8*i,23);box(post,18,71+7*i,10,0xfcc579);E(post,0,72+7*i,0,18,21,10,0xfcc579);
        }
    }
}
void bridge(T m){
    for(int j=0;j<17;j++){
        float x=(j-8)*51,y=62*(1-sq(x/431));
        T beam=m.at(x,y,0).rz(-.26f*x/430);
        box(beam,24,18,115,blend(WOOD,0xfab562,.15f+.75f*randf(j)));
        for(int side:{-1,1}){
            if(j%4==0){T post=beam.at(0,0,108*side);tube(post,{0,-50,0},{0,112,0},13,11,WOOD);sphere(post,{0,114,0},14,WOODL);}
            if(j!=16)stick(beam,{0,96,108.f*side},{52,96,108.f*side},7,WOODL);
        }
    }
}
void pine(T m,int c){
    tube(m,O,{0,202,0},18,10,BARK);
    for(int k=0;k<4;k++){
        float r=108-k*17;
        T b=m.at(0,57+71*k,0);
        tube(b,O,{0,172-10.f*k,0},r,1,tint(c,.83f+k*.078f),SATIN,17);
        for(int j=0;j<8;j++){
            T branch=b.ry(j*TAU/8).at(0,20,r*.69f).rx(-.67f);
            oval(branch,r*.35f,62,r*.195f,tint(c,.83f+k*.091f));
        }
    }
}
void bush(T m,int hue,int seed,int n=21){
    for(int k=0;k<n;k++){
        V c{(randf(seed+k*3)-.5f)*296,randf(seed+79*k)*125,randf(seed+k*103)*106-40};
        float radius=36+68*randf(437*k+seed);
        E(m,c.x,c.y,c.z,radius*1.16f,radius*.9f,radius,tint(hue,.83f+randf(126*k+seed)*.28f),FELT);
    }
}
void tree(T m,int seed,bool apples=false,bool birch=false){
    float ht=546+73*randf(seed),s=randf(seed+618)-.5f;
    V top{s*130,ht,6};int trunk=birch?0xffebbf:0x98613a;
    tube(m,O,top,69,32,trunk,SATIN,22);tube(m,O,top*.36f,99,50,trunk,SATIN,21);
    for(int i=0;i<8;i++){
        float a=i*TAU/8.f;spindle(m.ry(a),{0,163,0},{0,-24,173},31,39,trunk);
        if(birch){T b=m.at(top*((i+1)*.102f)).ry(-.97f+1.75f*randf(i+seed));oval(b.at(0,0,68-i*3.6f),20+25*randf(i*7),7,4,COCOA);}
        else if(i%2==0)spindle(m.ry(a),{0,4,64},{s*115,416,39},6,8,tint(trunk,.81f));
    }
    for(int i=0;i<5;i++){
        float a=TAU*(i+.27f)/5;V target=top+V{230*sinf(a),-50+92*randf(i*13+seed),cosf(a)*163};
        V base=top*.49f;V joint=(base+target)*.5f+V{56*sinf(a),-28,33*cosf(a)};
        tube(m,base,joint,34,27,trunk);sphere(m,joint,27,trunk);tube(m,joint,target,27,14,trunk);
        T canopy=m.at(target);int c=blend(0x39904a,0x9dd140,randf(seed*13+i)*.78f);
        bush(canopy,c,seed+i*128,15);
        for(int j=0;j<13;j++){
            T b=canopy.at((randf(j+12)-.5f)*284.f,173+50*randf(j*83),62*randf(j*11));
            sphere(b,O,53+44*randf(j*433),blend(c,0xc5e543,.33f));
        }
        if(apples)for(int k=0;k<5;k++)apple(canopy.at((k-2)*74,2+116*randf(89*i+k),154).scale(.24f));
    }
    bush(m.at(top+V{12,170,0}).scale(1.35f),0x90c934,seed,22);
}
