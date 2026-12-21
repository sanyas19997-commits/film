#pragma once
#include "magic.h"
// One consistent tracking route, with different camera beats for each encounter.
const float objHeight[]={0,581,448,462,341,487,432,336,617,554,352,338,416,471,0,441,296,472,326,418,442,289,415,313,346,354,540,404,493,293,385,424,329,267};
void lesson(const Scene& c, float t,float mouth){
    int n=c.number;float d=c.dur,v=c.at("reveal"),a=c.at("answer"),f=c.at("together"),discover=c.at("discovery"),ask=c.at("ask"),guess=c.at("guess");
    float enter=ss(-.38f,2.14f,t),reveal=ss(v-.59f,v+1.26f,t),speak=win(t,v,v+.68f,a-.38f,a+.04f),answer=win(t,a-.2f,a+.45f,f-.28f,f+.19f),out=ss(d-1.47f,d+.08f,t);
    float close=win(t,discover-.94f,discover+1.21f,v-1.04f,v+1.05f);
    float travel=1-enter+out;float track=ss(.1f,2.46f,t),q=randf(n*919);
    float ready=guess>0?ss(ask+.01f,min(ask+1.59f,guess-.14f),t):ss(.17f,1.98f,t);
    bool fly=n==16||n==18||n==19;bool low=n==4||n==7||n==21||n==23||n==24||n==25||n==29||n==30;
    bool tableTop=n==22||n==23||n==32;
    float wide=win(t,.08f,1.46f,2.12f,3.89f);
    Camera cam;
    // Approach the find, then open the framing before its letters appear.
    float approach=ss(-.38f,.9f+1.5f*q,t);
    float focus=win(t,discover-.85f,discover+1.06f,v-1.35f,v-.08f);
    float openSpace=ss(v-1.06f,v+.28f,t);
    float extra=(n==1||n==2||n==8||n==17||n==19||n==33)?.022f:.049f+.059f*q;
    cam.zoom=1+.026f*sinf(.47f*t+n*1.22f)+.072f*close+extra*focus+.032f*answer+.026f*speak-.044f*travel-.049f*(1-approach);
    cam.pan=36*(1-track)-32*out+(q-.5f)*55+11*sinf(.44f*t+n)-34*close+49*(1-approach);
    cam.dy=7*cosf(t*.35f+.81f*n)+11*close-16*focus;
    if(n==14){cam.zoom+=.05f*close;cam.pan+=73*(1-reveal);}
    setting(c,cam,t);backAction(c,cam,t,0);
    float bx=438+43*(q-.5f)-228*(1-enter)+82*out+78*close-49*reveal-(35+61*(1-reveal))*openSpace;
    float by=921-30*q+17*reveal-34*(1-enter);
    float sc=.877f+.068f*q+.021f*close-.049f*reveal;
    if(n==14){bx+=255*(1-.6f*reveal);sc+=.072f;by+=17;}
    if(n==33){bx+=148*(1-reveal);sc+=.05f;}
    if(n==8){float cross=1-ss(-.34f,2.5f,t);bx+=186*cross;by-=264*cross;sc-=.39f*cross;}
    if(n==31)bx+=106*(1-reveal);
    float lookObject=win(t,.04f,.9f,v-.9f,v+.49f);float lookBack=win(t,v+.05f,v+.68f,v+1.4f,v+2.5f);
    float again=win(t,f-.19f,f+.45f,d-1.23f,d-.78f);
    Pose p;
    p.mouth=mouth;p.walk=sat(travel*1.56f);p.look=.76f*lookObject+.58f*lookBack+.24f*again+.17f*speak+.035f*sinf(t*2.08f);
    p.lookY=lookObject*(fly?.93f:low?-.66f:.16f)+.7f*lookBack;
    p.point=.99f*win(t,discover-.1f,discover+.64f,discover+1.57f,discover+2.57f)+.91f*win(t,v-.41f,v+.53f,v+1.69f,v+2.74f);
    p.point=sat(p.point+.62f*again);p.lean=(low?.93f:.37f)*close+.25f*answer;
    p.tilt=(n%2?-1:1)*.14f*(.65f*answer+.55f*wide)+.032f*sinf(2.35f*t);
    p.wave=win(t,f+.27f,f+.93f,d-1.18f,d-.48f)*(n%3==1?.99f:0.f);p.cheer=win(t,d-2.27f,d-1.69f,d-1.17f,d-.43f)*(n%3==0?.9f:0.f);
    p.proud=n==14?win(t,1.54f,2.76f,v-.29f,v+.53f)+again*.84f:0;
    if(n==31){p.listen=win(t,.61f,1.19f,2.19f,2.69f);p.lean+=.19f*p.listen;}
    if(ask>0){p.lean+=.34f*win(t,ask+.11f,ask+1.1f,guess-.11f,guess+.69f);p.look*=1-.95f*win(t,guess-.61f,guess+.01f,discover-.74f,discover+.72f);}
    if(n==33){p.hold=win(t,0,.63f,3.54f,v+.1f);p.lookY=.79f*(1-ss(.45f,1.33f,t))-.23f*p.hold;}
    // Camera dollies to the find, then opens space for the upper- and lowercase pair.
    // Keep each find clear of the letters during the reveal, especially the big aerial shapes.
    float objx=1223+252*ss(v-1.04f,v+.54f,t)+79*(q-.5f)+43*sinf(t*.302f+.3f*n)*(1-reveal);
    float objy=878+18*sinf(n*4.f)+11*reveal;
    float arrive=243*(1-ready);float os=(objHeight[n]/sizes[n].height)*(1+.093f*close-.076f*reveal);
    float turn=-.212f+.141f*sinf(.98f*t+n)+.18f*reveal;float lean=.034f*sinf(1.94f*t+.3f*n);
    if(n==1){objy=792+42*reveal;turn=-.205f+.28f*sinf(t*.93f);}
    if(n==2){objx=1617-221*ready+31*reveal;objy=695-91*(1-ready);arrive=0;os*=.41f+.59f*ready;}
    if(n==3||n==6){objx-=66*(1-reveal);arrive=502*(1-ready);}
    if(n==4||n==5||n==31){arrive=21*(1-track);lean=0;objx+=18;turn=-.22f+.044f*sinf(t*.46f);}
    if(n==7||n==21||n==25){objx+=173*(1-ss(.28f,d-1,t));arrive*=.37f;turn=-.13f+.077f*sinf(t);}
    if(n==8){objx+=49*reveal+12;arrive=84*(1-ready);}
    if(n==9){objx+=61*cosf(t*1.75f)*(1-.61f*reveal);arrive*=.96f;}
    if(n==10){objx+=138*cosf(t*1.17f)*(1-.64f*reveal);turn=.07f*sinf(.49f*t);}
    if(n==11||n==12||n==29){objy=864;arrive=86*(1-ready);}
    if(n==15){objx+=65*reveal;turn=.11f+.14f*sinf(t*.79f);}
    if(n==16){objx+=88*sinf(t*.52f)*(1-.41f*reveal);objy=453+26*sinf(.987f*t);}
    if(n==17){objy=802;objx=1428+38*sinf(.41f*t);arrive=0;objy-=226*(1-ready);}
    if(n==18){objx=1298+159*reveal;objy=557+16*cosf(.77f*t);turn=.028f*sinf(1.24f*t);arrive=0;os*=.84f;}
    if(n==19){objy=403+16*sinf(t*1.32f);objx+=64;arrive=0;}
    if(n==21){objy=817;objx-=53;}
    if(tableTop){objx=1423+17*sinf(t*1.41f);arrive=0;objy=665;}
    if(n==22){objy=479-41*sinf(t);objx+=49;}
    if(n==23){objx+=247*(1-ready);os*=.55f+.45f*ready;}
    if(n==26||n==27){objx=1151+180*reveal;objy=n==26?902:850;arrive=0;}
    if(n==26){objx+=36*sinf(t*1.3f);}
    if(n==28){objy=861;arrive=54*(1-ready);objx+=37;}
    if(n==29){objx+=23;turn=-.14f+.24f*sinf(t*.66f);}
    if(n==30){arrive=58*(1-ready);objx+=27;turn=.026f*cosf(.91f*t);}
    if(n==31){objx=1396+76*reveal;turn=-.095f;os*=.931f;}
    if(n==33){
        float catchIt=ss(.1f,1.18f,t),offer=ss(3.93f,v+.68f,t);
        objx=(1-offer)*(bx+67*(1-catchIt)+57)+offer*1457;objy=(1-offer)*(127+(by-439)*catchIt)+offer*(613+15*sinf(t*1.72f));
        os*=.56f+offer*.54f;arrive=0;turn=-.42f+.31f*sinf(t*1.68f);
    }
    objx+=arrive;
    float groundWidth=os*sizes[n].width*.39f;
    if(n!=14&&n!=22&&!fly&&n!=33)cam.ground(objx,objy-1,groundWidth,os*43,n==2?.44f:.89f);
    if(n==33)cam.ground(1439,894,161,36,.55f*reveal);
    if(n==19)spot(cam.x(objx),cam.y(objy),419,408,0xffff89,.73f);
    cam.ground(bx,by,sc*251,sc*64);
    for(int j:{-1,1})cam.ground(bx+j*78*sc,by+1,sc*83,sc*25,.75f);
    T hero=cam.at(bx,by,sc,283);bublik(hero,t,p);
    if(n!=14){
        T prop=cam.at(objx,objy,os,n==33?651:91,n==29?.251f:.11f).ry(turn).rz(lean);
        object(prop,n,t,1);
        if(n==4){
            float u=ss(.3f,2.55f,t);leaf(prop.at(67+96*u,237-208*u,46).rz(1.39f+u*4.67f),95,0xf08824);
            float k=fract(t*.33f);sphere(prop,{118+6*sinf(4*k),163-k*157,48},9,0xacffff,GLASS);
        }
        if(n==5){for(int j=0;j<4;j++){float u=fract(t*.32f+.25f*j);V sm=prop({146+53*sinf(2.6f*u),434+147*u,-65});spot(sm.x,H-sm.y,29+u*43,41+u*38,0xfff9da,.59f*(1-u));}}
        if(n==7){T fern=cam.at(objx+182,883,.76f,287);plant(fern,7);}
    }
    if(n==13||n==4||n==6||n==20){
        float ex=1248+217*sinf(.85f*t),ey=291+51*cosf(t*1.63f);
        if(n==13){ex=1101+178*sinf(.86f*t);ey=425+108*cosf(t);}
        if(n!=13){ex=698+163*cosf(.78f*t);ey=133+68*sinf(t*1.66f);}
        butterfly(cam.at(ex+reveal*389,ey-91*reveal,.82f,866),t);
    }
    contact();foreground(c,cam,t);
    string num=to_string(n);
    float elapsed=t-v;float fade=ss(-.055f,.23f,elapsed)*ss(d-.24f,d-.94f,t);
    float cx=(n==14?1250.f:948.f)+8*sinf(t*.78f),cy=348+10*sinf(t*1.8f);
    if(n==14)cy=357;
    if(n==8||n==21)cx-=15;
    if(n==26||n==27)cx-=31;
    if(n==31||n==28||n==30||n==29){cx=931;cy=323+5*sinf(1.59f*t);}
    if(n==2||n==17)cx=919;
    float pulse=.038f*bell(t,f+.17f,.38f);float size=(.74f+.26f*ss(-.1f,.42f,elapsed)+.041f*bell(elapsed,.44f,.21f)+pulse+.046f*answer)*(.926f+.018f*sinf(n));
    if(n==14)size*=1.13f;
    float revealSoon=ss(v-1.33f,v-.52f,t);
    if((n==28||n==30)&&t>=discover){
        float opacity=ss(discover,discover+.5f,t)*ss(d-.39f,d-1,t);
        float y=535+105*revealSoon;float scp=.83f-.05f*revealSoon;
        alphabet("before"+num,cx+25*(1-revealSoon),y,scp,opacity);
    }
    if(fade>.001f){
        float rise=38*(1-ss(0,.56f,elapsed));
        spot(cx,cy,374,270,0xfff1a2,.48f*fade);
        magic(cx,cy,298,195,t,fade*(.68f+.32f*bell(elapsed,.5f,.59f)));
        alphabet("pair"+num,cx,cy+rise,size,fade,1-.13f*ss(.51f,-.1f,elapsed));
        if(n==28||n==30)alphabet("sign"+num,cx,527,.88f,fade);
        if(n==11)alphabet("short",cx,538,.8f,fade);
        float wfade=fade*ss(.36f,.96f,elapsed),wy=n==28||n==30?788:n==11?698:638;
        if(n==28||n==30){
            float angle=0;T arrow=stage(cx,697,3000,.76f,0);
            stick(arrow,{0,19,0},{0,-13,0},4.4f,TEALD);for(float s:{1.f,-1.f})stick(arrow,{s*13,0,0},{0,-13,0},4,TEALD);
        }
        float wsize=n==30?.92f:.967f;
        if(n==17||n==21||n==25||n==23)wsize=.883f;
        alphabet("word"+num,cx,wy+19*(1-wfade),wsize*(1+pulse),wfade);
        if(answer>0){
            float remain=sat((f-t)/(f-a));for(int i=-1;i<2;i++){float u=sat(remain*3-i-1);
                float y=wy+93+6*sinf(t*3.4f+i*.85f);float xx=cx+i*42;
                spot(xx,y,17,17,INK,.38f*answer);glint(xx,y,13,answer*(.21f+.79f*u));}
        }
    }
    if(guess>0&&t>guess-.28f&&t<discover){
        float alpha=win(t,guess-.2f,guess+.37f,discover-.55f,discover);
        for(int i=-1;i<2;i++)glint(870+i*43,478+16*sinf(t*4+i),17,alpha);
    }
    sparkAway(c,t,cx,cy);
}
