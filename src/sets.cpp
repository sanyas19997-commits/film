// Set paintings rendered once from the same 3D props as the animated foreground.
#include "scenery.h"
int id=0,seed=0;
float r(int i){return randf(i+seed);}
int colors[]={0xffffff,0xff745e,0xff93bb,0xffd016,0xfff2c1,0xbe7bff,0xff9334};
void haze(int col,float amount){
    for(int y=0;y<H;y++){
        int a=int(sat(amount*(.62f+.54f*ss(240,580,y)))*256);
        for(int x=0;x<W;x++)frame[y*W+x]=mixp(frame[y*W+x],pix(col),a);
    }clearDepth();
}
void skies(bool evening,bool rain){
    int c1=evening?0x8994e5:rain?0x72a9c3:0x46bce9,c2=evening?0xffb7a2:rain?0xabbccf:0xb3eef7,c3=evening?0xffdf89:rain?0xebeace:0xfff7c9;
    for(int y=0;y<H;y++){
        int c=blend(blend(c1,c2,ss(-60,397,y)),c3,ss(253,620,y));
        fill(frame+y*W,frame+(y+1)*W,pix(c));
    }
    float sx=evening?615:1350,sy=evening?326:165;
    spot(sx,sy,559,576,0xfffeaf,evening?.5f:.22f);
    if(evening){spot(sx,sy,166,165,0xffed99,.78f);oval(stage(sx,sy),79,79,1,0xfff5ad,LIT);}
    for(int i=0;i<15;i++){
        float s=.28f+.74f*r(i*91);float x=r(451*i)*W;
        cloud(stage(x,103+r(171*i)*288,0,s,.01f),evening?0xffddbd:rain?0xcedae6:0xfaffff);
    }
    haze(evening?0xffcda6:0xd2faf2,.16f);
}
void hills(float horizon,bool high,bool evening){
    int far=evening?0x967fa5:0x62adbc;
    for(int j=0;j<2;j++){
        for(int k=0;k<14;k++){
            float w=160+180*r(47*k+735*j),h=(high?2.1f:1)*(88+102*r(k*98+j));
            float x=161*k-89,y=horizon+72+63*r(k*35);
            T m=stage(x,y,0,1,.04f);int c=blend(far,0xb4dbce,r(k*11+61)*.39f);
            if(high){
                tube(m,{0,-63,0},{0,h,0},w,4,c,SATIN,7);
                tube(m,{0,h*.69f,0},{0,h+3,0},w*.32f+9,6,0xfffbf4,SATIN,7);
                for(int s=0;s<5;s++){
                    T ridge=m.ry(-1.05f+s*.47f);spindle(ridge,{0,h+7,0},{0,h*.57f,w*.42f},12,10,WHITE);
                }
            }else E(m,0,0,0,w*1.41f,h,w*.49f,c);
        }
        haze(evening?0xffc290:0xd8efdc,.31f);far=evening?0x688482:0x479c88;
        horizon+=43;
    }
}
void woodline(float at,bool evening){
    for(int n=0;n<3;n++){
        int c=n==0?0x348c88:n==1?0x267a66:0x459c4b;
        for(int i=0;i<67;i++){
            float x=i*31-38,y=at+43*n-33*sinf(i*.124f+.86f*n)+28*r(i+951*n);
            float size=.088f+.12f*r(i*289+n*97)+n*.08f;
            T a=stage(x,y,0,size,.07f);
            if(r(i*693+n)>.47)pine(a,tint(c,1.26f));
            else {stick(a,O,{0,197,0},13,BARK);E(a,0,181,0,100,141,94,tint(c,1.09f+.21f*r(i)));}
        }
        haze(evening?0xffd8a4:0xd2fae8,.20f-.04f*n);
    }
}
void water(float y0,float y1,bool evening){
    for(int y=int(y0);y<y1;y++){
        float v=(y-y0)/(y1-y0);
        int c=blend(0x86e8ef,0x29adbb,ss(0,.66f,v));
        if(evening)c=blend(c,0xffbe80,.39f);
        int ref=max(0,int(2*y0-y));
        for(int x=0;x<W;x++){
            int x1=min(W-1,max(0,x+int(9*sinf(x*.031f+y*2.34f))));
            frame[y*W+x]=mixp(pix(c),frame[ref*W+x1],int(90*(1-sat(v*1.63f))));
        }
    }
    for(int i=1;i<212;i++)spot(r(i*72)*W,y0+r(12*i)*(y1-y0),10+r(329*i)*86,.7f+2.6f*r(i),i%2?0xfcffe6:0x208aa3,.4f);
    clearDepth();
}
void lawn(float y0,bool path,bool fan=false){
    float side=r(186)*2-1;
    for(int y=int(y0)-30;y<H;y++){
        float v=sat((y-y0)/(H-y0)),width=26+v*v*524,cx=982+322*sinf(6*v+.79f+id)*(.77f-v*.36f)+side*234;
        for(int x=0;x<W;x++){
            float top=y0+12*sinf(x*.007f+id)+7*sinf(x*.035f)+3*sinf(.13f*x);
            if(y<top)continue;
            float m=sinf(x*.005f+y*.013f),shade=.96f+.061f*m+.038f*sinf(.008f*x-.037f*y);
            int grass=blend(0xbfdd49,0x75bd3d,ss(.12f,1,v));
            int clr=tint(grass,shade);
            float cY=869+27*sinf(.004f*x+id),cWidth=102+31*sinf(x*.0056f+.87f);
            float dist=min(path?fabsf(x-cx)-width:1000.f,fabsf(y-cY)-cWidth);
            if(fan)dist=min(dist,sqrtf(sq((x-960)*.29f)+sq(y-823))-214);
            int step=0xe9a85a;float fuzz=sinf(x*.051f+y*.06f)+sinf(x*.033f-y*.055f);
            if(dist+fuzz*2<8)clr=blend(clr,blend(step,0xffdf97,shade-.07f),1-ss(-9,7,dist+fuzz*2));
            frame[y*W+x]=pix(clr);
        }
    }
    clearDepth();
    for(int i=1;i<360;i++){
        float x=W*r(i*7),y=y0+r(i*57)*(H-y0);bool road=(frame[int(y)*W+int(x)]&255)>211;
        if(road)spot(x,y,4+30*r(i),1+6*r(791*i),r(i*13)<.7f?0xfff7ad:0xdd8542,.5f);
        else if(i%2)spot(x,y,10+85*r(i),6+17*r(i*23),0xe7ff88,.22f);
    }
}
void thicket(float y,float s,bool apples,bool birch,bool sparse){
    for(int k=-1;k<11;k++){
        float x=k*236+97*r(k*367);if((x>471&&x<1483&&sparse)||fabsf(x-950)<215)continue;
        float z=s*(.72f+.45f*r(k+79));
        shadow(x,y,169*z,50*z,.58f);tree(stage(x,y,-x*.08f,z),seed+93*k,apples,birch&&k%2);
        bush(stage(x+86,y+36,319,z*.64f),0x71bd41,k*3+seed,9);
    }clearDepth();
}
void smallthings(float lawnY,bool field){
    for(int k=1;k<(field?471:249);k++){
        float x=r(k*93)*W,y=lawnY+r(k*817)*(H-lawnY);
        if(y<0||y>=H)continue;
        float s=.08f+.21f*r(k*39)+.52f*sq((y-lawnY)/(H-lawnY));
        if((frame[int(y)*W+int(x)]&255)>219)continue;
        T a=stage(x,y,y,.89f*s);
        if(r(k*428)>(field?.3f:.74f))flower(a,63*r(k*12),colors[k%7],k%2?6:8);
        else if(k%3)plant(a.scale(.65f),4,blend(0x7ebd2d,0x4c9b26,r(57*k)));
        else E(a,0,0,0,43,20,31,k%2?0xd3b28c:0xa9a77f);
    }
    for(int j:{0,1}){
        T grp=stage(j*W+(1-2*j)*48,820,j*70,1.05f);
        bush(grp,0x409f43,seed+812*j,16);
        for(int i=0;i<5;i++){
            float x=j*W+(1-2*j)*(i*49+21.f);float y=834+i*13;
            T m=stage(x,y,1438+i*18,.58f+r(i)*.29f);
            if(id==3||i==3)fungus(m.scale(.5f+r(i*127)*.25f),i%2?0xed4b27:0xcf7128,i%2==1);
            else plant(m,6,0x69bd37);
        }
    }clearDepth();
}
void waterlife(float y0,float y1){
    for(int i=0;i<14;i++){
        float x=1610+240*sinf(i*121.f);if(i%2)x=299+249*cosf(i*39);
        float y=y1-33-101*r(i+76);T a=stage(x,y,y,.47f,.25f);
        E(a,0,0,0,119,8,77,0x55ac35);
        if(i%4==1){for(int j=0;j<9;j++)oval(a.ry(j*TAU/9).at(0,17,22).rx(.75f),12,32,11,0xff94ba);sphere(a,{0,22,0},22,0xffdb43);}
    }
    for(int j:{0,1})for(int i=0;i<12;i++){
        float x=j*W+(1-2*j)*(49+354*r(i*64+j));T m=stage(x,y1-8*r(i),879,.44f+.36f*r(i*39));
        plant(m,5);T reed=m.rz(.6f*r(i*67)-.29f);
        stick(reed,O,{0,211,0},4,0x6a9b21);stick(reed,{0,169,0},{0,216,0},12,0x88412b);
    }clearDepth();
}
void boards(int y,bool wall=false){
    for(int i=y;i<(wall?700:H);i+=wall?102:81){
        int c=blend(0xffc57e,0xb76549,.13f+r(i+5)*.35f);
        T m=stage(960,i+43,0,1,0);box(m,975,wall?48:38,2,c);
        for(int j=0;j<27;j++){
            float x=r(i*101+j)*W;spot(x,i+10+r(j*623)*51,56+r(i*j)*120,1+r(j*7)*5,j%2?0xffec99:0x8c3f31,.25f);
        }
        for(int k=0;k<4;k++)box(m.at(k*540-1031+182*(i%2),0,1),3,40,2,0x9c452d);
    }clearDepth();
}
void studio(){
    fill(frame,frame+N,pix(0x804433));boards(0,true);boards(683,false);
    for(int x:{100,940,1820})box(stage(x,292,0,1,0),31,402,29,0x9c5434);
    for(int x:{425,1480}){
        for(int k=0;k<2;k++){
            T base=stage(x,297+289*k,107,1,.08f);box(base,311,17,63,WOOD);box(base.at(0,17,0),321,8,61,WOODL);
            for(int j=-2;j<=2;j++){
                T f=base.at(j*117,27,0).scale(.8f);
                if((j+k)%3==0){T jar=f.at(0,59);oval(jar,48,61,48,j%2?0x44b4aa:0xd7473d,GLASS);tube(jar,{0,33,0},{0,73,0},25,29,0x38a69b);tube(jar,{0,73,0},{0,87,0},28,32,BARK);}
                else if((j+k)%3==1)plant(f.scale(1.31f),8);
                else{box(f.at(0,48,0),49,48,42,colors[(j+3+k)%7]);box(f.at(0,49,0),9,48,44,0xffce60);box(f.at(0,92,0),55,7,50,WHITE);}
            }
        }
    }
    windowpane(stage(951,302,621,4.52f,.01f));spot(951,315,510,480,0xffdf83,.32f);
    for(int i=0;i<6;i++)spot(745-i*97,557+i*76,374,157,0xfff19a,.16f);
}
void flyover(){
    skies(false,false);hills(413,true,false);woodline(481,false);
    for(int y=550;y<H;y++)for(int x=0;x<W;x++){
        float dist=sqrtf(sq((x-927)*.35f)+sq(y-775));float river=fabsf(x-661-141*sinf(y*.018f));
        int c=(dist<131+8*sinf(.021f*x)||river<37)?0x58cee3:blend(0xb7d950,0x429951,.5f+.39f*sinf(x*.009f+y*.021f));frame[y*W+x]=pix(c);
    }
    for(int i=0;i<212;i++){
        float x=r(i*144)*W,y=538+511*r(i+875);if((frame[int(y)*W+int(x)]>>16&255)>180)continue;
        T a=stage(x,y,y,.12f+(.15f*r(i*76)),.52f);
        if(i%18==0)cottage(a,0);else if(i%3==0)pine(a,PINE);else tree(a.scale(.57f),i*127);
    }
    bridge(stage(534,946,1700,.36f,.63f));haze(0xffedb9,.14f);
}
void world(int scene){
    reset();id=scene;seed=57+311*id;
    bool evening=id==10,rain=id==12,watered=id==4||id==5||id==11;
    if(id==8){studio();return;}
    if(id==14){flyover();return;}
    skies(evening,rain);hills(id==9?464:476,id==9||id==7||id==13||rain,evening);
    woodline(watered?438:503,evening);
    if(watered){
        thicket(527,.57f,false,true,true);haze(0xb2edf0,.23f);
        water(520,789,false);
        waterlife(535,750);
        if(id==4)bridge(stage(762,661,550,.91f,.29f).ry(.34f));
        if(id==5){
            T deck=stage(1352,667,755,.97f,.39f).ry(.44f);
            for(int i=-6;i<=6;i++)box(deck.at(i*52,0,0),25,16,193,i%2?WOODL:WOOD);
            for(int j:{-1,1})tube(deck,{j*303.f,-91,151},{j*303.f,67,151},22,22,WOODS);
        }
    }
    float at=watered?735:(id==7||id==9||rain)?567:618;
    if(!watered)for(int y=529;y<660;y++)for(int x=0;x<W;x++){
        float rim=563+13*sinf(x*.0071f)+3*cosf(x*.071f);
        float fade=ss(rim-22,rim+19,y);int idx=y*W+x;
        frame[idx]=mixp(frame[idx],pix(blend(0x71bc4a,0xc3db5d,ss(522,620,y))),int(fade*255));
    }
    lawn(at,!watered,id==1||id==10||id==13);
    if(id==3)for(int j=0;j<14;j++)shadow(100+r(128*j)*1660,619+r(539*j)*109,92,16,.71f);
    if(id==9)for(int i=0;i<11;i++)shadow(52+r(299*i)*1724,620+73*r(i+17),79,15,.71f);
    if(id==2||id==3){thicket(613,.96f,false,id==2,false);haze(0xdaebb6,.21f);}
    if(id==1||id==10){
        tree(stage(1502,709,221,1.08f),418,true);tree(stage(99,684,62,.9f),266,true);
        if(id==10)cottage(stage(423,626,114,.95f).ry(.31f),.22f);
    }
    if(id==13){
        tree(stage(1780,623,31,.84f),31);cottage(stage(1252,637,41,1.28f).ry(-.36f),.57f,0x29817f);
        for(int j=0;j<9;j++)box(stage(j*91,594,45,.9f),29,113,22,0xffc090);
    }
    if(id==2||id==3||id==6||id==7||rain||id==9){thicket(681,.78f,id==6,false,true);haze(evening?0xffdb85:0xffefae,.15f);}
    if(id==3){for(int j=0;j<14;j++){float x=100+r(128*j)*1660,y=619+r(539*j)*109;fungus(stage(x,y,y,.28f+r(j+8)*.48f),j%2?0xc8472c:0xca6721,j%2==0);}}
    if(id==7||rain)cottage(stage(1510,579,208,.63f),.08f,0x138974);
    if(id==9){
        for(int i=0;i<11;i++){
            T a=stage(52+r(299*i)*1724,620+73*r(i+17),93*i,.65f+r(i*43)*.66f);
            E(a,0,45,0,71,62,72,0x9c8ea5);plant(a.at(38,21,47).scale(.66f),6);
        }
    }
    smallthings(at+31,id==6||id==7||rain);
    if(id==1||id==2||id==3||id==4||id==10||id==11){
        for(int j:{-1,1}){
            T treeBase=stage(962+j*889,751,1943,1.32f+j*.083f);
            shadow(treeBase.p.x,745,239,69,.61f);tree(treeBase,512+j+seed,id==10||id==1,id==4&&j==-1);
            plant(treeBase.at(0,0,151),9,0x448f36);
        }
    }
    if(evening)haze(0xffb475,.105f);if(rain)haze(0x768ea1,.24f);
    if(!rain)for(int y=0;y<H;y++){
        float dy=y/1080.f;
        for(int x=0;x<W;x++){
            float dx=(x+y*.47f-883);float shine=expf(-sq(dx/204.f))*.11f+expf(-sq((dx-203)/63.f))*.14f+expf(-sq((dx+212)/48.f))*.078f;
            unsigned index=y*W+x;
            frame[index]=mixp(frame[index],pix(0xfff7b8),int(shine*(1-dy)*256));
        }
    }
}
void edge(){
    reset();
    for(int j:{0,1}){
        for(int i=0;i<13;i++){
            float x=j*W+(1-2*j)*(i*51.f),y=1096+i*8;
            T m=stage(x,y,29*i,1.66f-randf(i+51)*.58f,.07f);
            if(i%3)plant(m,6,0x36983d);else flower(m.scale(1.53f),i+2*j,colors[(i+2)%7],7);
            if(i<5)plant(stage(x,y-41,671,1.42f),4,0x167844);
        }
        for(int i=0;i<13;i++){
            T b=stage(j*W+(1-2*j)*(i*42),118-i*16,49*i,1.31f).rz(PI);
            plant(b,5,0x368944);if(i%3)leaf(b,173,0x75b931,.76f*j);
        }
    }
}
int main(int argc,char** argv){
    if(argc<2)return 1;root=argv[1];fs::create_directories(root+"/art/sets");
    for(int a=1;a<=14;a++){
        world(a);writeimg(root+"/art/sets/set"+to_string(a)+".png",frame);
    }
    edge();writeimg(root+"/art/sets/leaves.png",frame);
}
