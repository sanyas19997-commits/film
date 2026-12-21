#pragma once
#include "letters.h"
void home(const Scene& c,float t,float lip){
    float d=c.dur;float emerge=ss(2.69f,6.42f,t),go=ss(c.at("gate")-.75f,d-.59f,t),reveal=ss(1.55f,3.73f,t);
    Camera cam;cam.zoom=.92f+.085f*ss(1.4f,6.9f,t)+.043f*sinf(t*.33f);cam.pan=-101*ss(1,8,t)+66*ss(15,19,t)-66*go;
    setting(c,cam,t);
    float hx=772-232*emerge;T house=cam.at(hx,786,1.39f,-960,.049f).ry(.137f);
    cam.ground(hx,789,442,93,.88f);cottage(house,ss(2.05f,3.36f,t)*(1-ss(5.27f,7.04f,t)),0xde4033,true);
    for(int j=0;j<5;j++){float u=fract(.16f*t+.2f*j);V smoke=house({138+59*sinf(u*2.5f),436+139*u,-62});spot(smoke.x,H-smoke.y,43+u*71,42+u*53,0xfff9da,.63f*(1-u));}
    for(int i=0;i<5;i++)flower(cam.at(1071+153*i,775+61*sinf(i),.74f+.68f*randf(i),-429),t+i,0xff774a,7);
    float x=hx+34+457*emerge+358*go,y=770+134*emerge+32*go;float sc=ss(2.98f,3.67f,t)*(.286f+.606f*emerge)+.072f*go;
    if(sc>.002f){
        cam.ground(x,y,sc*231,sc*61);Pose p;p.mouth=lip;p.walk=win(t,3,3.6f,5.83f,6.61f)+ss(21.92f,23.1f,t);
        p.wave=win(t,4.11f,4.9f,7.32f,8.21f);p.proud=win(t,7.82f,8.04f,8.51f,9.1f);
        p.look=win(t,9.04f,10.11f,13.42f,14.78f)*.85f+.53f*go;p.lookY=.98f*win(t,9,10.5f,14.81f,15.36f);
        p.point=win(t,9.6f,10.46f,13.58f,14.74f)+win(t,20.94f,21.9f,23.6f,24.8f);p.cheer=win(t,16.8f,17.6f,18.69f,19.46f);
        p.tilt=.12f*sinf(1.34f*t);bublik(cam.at(x,y,sc,131),t,p);
    }
    T fence=cam.at(1459,946,.81f,722,.079f);gate(fence,ss(21.77f,24.98f,t));
    butterfly(cam.at(1262+245*sinf(t*.67f),351+127*cosf(.87f*t),.93f,1039),t,0xff8442);
    contact();foreground(c,cam,t);
    float alpha=ss(4.47f,3.23f,t);
    if(alpha>.001f){
        float y=26*(1-ss(-.6f,1.09f,t));
        spot(960,342,909,395,0x2c4329,.46f*alpha);
        spot(960,657,791,196,0xfff0bd,.68f*alpha);
        alphabet("main",960,284+y,.95f+.04f*ss(0,3.4f,t),alpha);
        alphabet("forest",960,466+y,.87f+.06f*ss(0,3.4f,t),alpha);
        alphabet("sub",960,657+y,.96f,alpha);magic(960,445,726,325,t,alpha);
    }
    if(t>5.6f)garland(t,0,8+ss(5.6f,8.34f,t)*187-186,.97f,963);
}
void quiz(const Scene& c,float t,float lip){
    float solution=c.at("solution"),solved=ss(solution,solution+.59f,t),d=c.dur,go=ss(d-1.65f,d+.31f,t);bool words=c.choices[0]>33;
    Camera cam;cam.zoom=.975f+.026f*sinf(t*.52f);cam.pan=-29*solved;
    setting(c,cam,t);
    bool crossing=c.key=="find_yo";
    float bx=305+go*(crossing?526:182),by=918-(crossing?291*go:0),scale=(.80f+.029f*sinf(.77f*t))*(1-(crossing?.46f:0.f)*go);
    Pose p;p.mouth=lip;p.look=.81f*ss(.6f,1.8f,t)*ss(solution+.48f,solution-.5f,t);p.point=win(t,.21f,1.14f,2.34f,3.12f)+win(t,solution,solution+.42f,d-2.17f,d-1.44f);
    p.tilt=.127f*sinf(t*1.43f);p.cheer=win(t,solution+.75f,solution+1.22f,d-1.55f,d-.91f);p.walk=go;
    cam.ground(bx,by,scale*205,scale*39);bublik(cam.at(bx,by,scale,79),t,p);
    if(c.key=="recall_l")woodland(cam.at(688,992,.57f,112).ry(.19f),13,t,.28f);
    if(c.key=="find_b")woodland(cam.at(1461,978,.54f,91),2,t,.31f);
    if(c.key=="word_g")leafBoat(cam.at(1229,813,2.36f,-248),t);
    float vanish=ss(d-.12f,d-.79f,t);string heading=c.key=="recall_k"?"recall":c.key=="recall_l"?"lisi":c.key=="word_g"?"find_g":"ask";
    for(int i=0;i<3;i++){
        float delay=.37f+i*.38f,enter=ss(delay,delay+.67f,t);
        if(enter<.02f)continue;
        float pick=i==c.correct?solved:0;
        float x=744+i*434,y=508+11*sinf(1.74f*t+2*i)+84*(1-enter)-23*pick;
        float size=(1+.108f*pick-.063f*solved*(1-pick))*enter*(.22f+.78f*vanish);
        int color=pick>.19f?0xffbd28:0x82d771;
        if(pick>.01f)spot(x,y,249,266,0xffe42d,.92f*pick);
        T pad=stage(x,y,-111,size,0);T plate=pad.rz(.3f+.046f*sinf(t*2+i));
        oval(plate,167,188,33,color);
        oval(plate.at(0,0,16),157,180,28,blend(0xfff7db,0xffec83,pick));
        if(c.key=="find_b")leaf(plate.at(38,167,-4),87,LEAF,-.72f);
        if(words){
            int item=c.choices[i]-100;Size shape=sizes[item];float os=min(267/shape.width,266/shape.height)*size;
            T toy=stage(x,y+shape.center*os,104,os,.12f).ry(-.24f+.18f*sinf(t+i));object(toy,item,t,.34f);
        }else alphabet("one"+to_string(c.choices[i]),x,y+7,size*.92f);
        if(pick>.02f)magic(x,y,196,191,t,pick);
    }
    foreground(c,cam,t);
    spot(1154,165,704,175,0x2c403f,.58f*vanish);
    alphabet(heading,1154,177,1,vanish*(1-solved));
    if(solved>.001f){
        if(words){
            alphabet("pair"+to_string(c.target),814,174,.46f,solved*vanish);
            alphabet("word"+to_string(c.target),1272,176,.91f,solved*vanish);
        }else alphabet("nice",1154,166,1,solved*vanish);
    }
    float choose=c.at("choose");if(t>=choose&&t<solution)for(int i=0;i<4;i++)glint(1049+i*57,789,14,ss(i+.78f,i+.96f,4*(solution-t)/(solution-choose)));
}
void flying(const Scene& c,float t,float lip){
    bool back=c.key=="return";float d=c.dur;
    float fly=win(t,c.at("rise")-.92f,c.at("rise")+2.89f,d-4.62f,d-.92f);
    float fit=ss(.11f,c.at("rise")-.4f,t);float landing=ss(d-2.f,d-.14f,t);
    Camera cam;setting(c,cam,t);
    for(int j=0;j<=2;j++){
        float x=2114-fract(t*.033f+.36f*j)*2401,y=355+133*sinf(2.214f*j+t*.218f);
        cloud(stage(x,y,-1947,.34f+.17f*j,.02f));
    }
    float x=873+145*sinf(t*.325f)+173*(fit-.53f);
    float y=1065-168*fly+22*sinf(1.29f*t)*fly;
    float scale=1.68f-.8f*fly+.044f*cosf(t);
    T craft=stage(x,y,0,scale,.046f).rz(.034f*sinf(1.41f*t));
    balloon(craft,t);
    float enter=ss(-.57f,2.36f,t),exit=ss(d-1.91f,d+.04f,t);
    Pose p;p.mouth=lip;p.look=.51f*cosf(.88f*t);p.walk=(1-enter)+exit;p.point=win(t,6.26f,7.36f,9.69f,10.71f);p.lookY=-.44f;p.wave=win(t,2.76f,3.56f,4.68f,5.92f);
    T rider=craft.at(-308*(1-enter)+242*exit,42+48*sinf(enter*PI)-39*exit,0).scale(.359f);
    bublik(rider,t,p);basket(craft,(1-enter)+exit);
    contact();
    {
        float u=1-ss(.09f,.87f,fly);for(int j=0;j<7;j++){
            float k=(j%2?1.f:-1.f);T layer=stage(960+k*(774+264*(1-u))+132*sinf(t*.63f+j),1443-u*363+67*cosf(j),1682,1.12f);
            bush(layer,back?0x87b656:0x6aaaa1,51*j,10);
        }
    }
    for(int j=0;j<9;j++){
        float dist=fract((t*.059f+j*.177f));float x=2114-2401*dist;
        if(j%3==1)spot(x,786+(j%2)*166,211,68,0xfffbef,.12f*fly);
    }
}
void celebration(const Scene& c,float t,float lip){
    float d=c.dur;Camera cam;float near=win(t,5.05f,10.31f,22,27.1f);cam.zoom=.97f+.083f*near;cam.pan=18*sinf(.31f*t);
    setting(c,cam,t);
    float light=33*ss(.04f,c.at("cheer"),t),entry=ss(0,4.39f,t);
    float cheer=win(t,4,4.91f,7.07f,7.76f);float wave=ss(c.at("wave")+.47f,c.at("wave")+1.42f,t);
    struct F{int n,x,y,h;};
    static const F group[]={
        {8,230,652,490},{1,407,626,356},{15,608,598,243},{3,729,673,279},
        {20,1190,624,259},{13,1377,630,274},{9,1572,631,336},{17,1713,675,275},
        {6,203,883,263},{2,421,907,261},{7,644,902,211},
        {12,1254,894,253},{23,1469,889,217},{24,1673,900,253},
        {21,793,1010,155},{25,1102,1008,159}};
    int i=0;
    for(auto v:group){
        float s=v.h/sizes[v.n].height;float f=ss(.18f+.119f*i,2.28f+.107f*i,t);float x=v.x+(v.x<960?-96:96)*(1-f),y=v.y+43*(1-f);
        cam.ground(x,y,s*sizes[v.n].width*.38f,28,.93f);
        float hop=(.5f+.5f*cosf(5.47f*t+.65f*i))*(cheer+wave)*14;
        T a=cam.at(x,y-hop,s*(.73f+.27f*f),v.y*2-1274).ry((v.x<960?.08f:-.09f)+.204f*sinf(t*1.91f+i)).rz(.068f*cosf(i+3.1f*t)*(cheer+wave));
        animal(a,v.n,t+.51f*i,.28f+.3f*wave);i++;
    }
    Pose p;p.mouth=lip;p.wave=wave;p.cheer=cheer;p.tilt=.103f*sinf(t*1.1f);p.proud=win(t,19.54f,20.4f,23.54f,24.44f);p.look=.48f*sinf(t*2.02f)*(1-entry);p.lookY=1-entry;p.lean=.44f*win(t,11.23f,12,16,17.4f);
    cam.ground(960,858,187,44);bublik(cam.at(960,858,.778f+near*.051f,446),t,p);
    contact();foreground(c,cam,t);garland(t,light,19,.936f);
    float wellDone=win(t,c.at("cheer")-.18f,c.at("cheer")+.89f,c.at("ask")-1.36f,c.at("ask")-.38f);
    float goodbye=ss(d-7.14f,d-6.18f,t);
    if(wellDone+goodbye>.001f){
        float k=wellDone+goodbye;
        spot(960,211,665,150,0x43283e,.76f*k);
        alphabet(wellDone>0?"light":"end",960,211,.87f,k);magic(960,199,436,85,t,k);
    }
    if(t>3.97f){for(int j=0;j<87;j++){
        float v=fract(.115f*(t-4)+randf(j*571));float x=W*randf(j*743)+41*sinf(t*3.14f+j*.86f),y=v*1090;
        float intensity=ss(3.97f,5,t)*max(.34f,max(wave,cheer));
        if(abs(x-960)<202&&y>228&&y<841)continue;
        sparkle(x,y,4+6*sq(sinf(t*3.13f+j)),intensity,j%2?GOLD:0xff7e83);
    }}
}
void shot(int ix,int f){
    const Scene& c=story.at(ix);float t=f/30.f;
    float lip=mouth.at(c.start+clamp(f,0,c.count-1));
    if(c.key=="start")home(c,t,lip);
    else if(c.number>0)lesson(c,t,lip);
    else if(c.correct>=0)quiz(c,t,lip);
    else if(c.key=="celebrate")celebration(c,t,lip);
    else flying(c,t,lip);
}
// The incoming and outgoing poses remain in motion during the 26-frame dissolve.
void renderFrame(int ix,int frameIndex){
    int stop=story[ix].count;
    if(ix>0&&frameIndex<13){
        shot(ix-1,story[ix-1].count+frameIndex);memcpy(tmp,frame,sizeof(frame));shot(ix,frameIndex);
        int a=int(256*ss(-13,13,frameIndex));for(int i=0;i<N;i++)frame[i]=mixp(tmp[i],frame[i],a);
    }else if(ix+1<int(story.size())&&frameIndex>=stop-13){
        shot(ix,frameIndex);memcpy(tmp,frame,sizeof(frame));shot(ix+1,frameIndex-stop);
        int a=int(256*ss(-13,13,frameIndex-stop));for(int i=0;i<N;i++)frame[i]=mixp(tmp[i],frame[i],a);
    }else shot(ix,frameIndex);
}
