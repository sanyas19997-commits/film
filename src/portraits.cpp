#include "bublik.h"
#include <chrono>
int main(int argc,char**argv){
    if(argc!=2)return 1;
    fs::create_directories(argv[1]);
    for(int i=0;i<5;i++){
        reset(); Pose pose;float t=1.7f;
        if(i==0){pose.wave=1;pose.mouth=.66f;}
        if(i==1){pose.look=1;pose.point=1;pose.lean=.65f;pose.mouth=.35f;}
        if(i==2){pose.look=1;pose.walk=1;t=2.25f;}
        if(i==3){pose.proud=1;pose.tilt=.14f;pose.mouth=.14f;}
        if(i==4){pose.cheer=1;t=2.3f;pose.mouth=1;}
        bublik(stage(960,996,0,1.17f),t,pose);contact();
        writeimg(string(argv[1])+"/bublik_"+to_string(i)+".png",frame);
    }
    auto start=chrono::high_resolution_clock::now();
    for(int i=0;i<45;i++){
        reset();Pose pose;pose.look=.4f;pose.mouth=.66f;pose.point=.6f;
        bublik(stage(490,922,0,.95f),1+i/30.f,pose);contact();
    }
    cout<<chrono::duration<double>(chrono::high_resolution_clock::now()-start).count()/45<<" s/frame (bear)"<<endl;
}
