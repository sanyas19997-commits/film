#include "journey.h"
// Limited-range BT.709, chroma box-filtered at the centre of each 2x2 tile.
static unsigned char planar[N*3/2];
void outputFrame(){
    for(int y=0;y<H;y+=2){
        int start=y*W;int u=N+start/4;
        for(int j=0;j<W;j+=2){
            int i=start+j;u32 a=frame[i],b=frame[i+1],c=frame[i+W],d=frame[i+W+1];
            auto r=[](u32 p){return int(p&255);};auto g=[](u32 p){return int(p>>8&255);};auto bl=[](u32 p){return int(p>>16&255);};
            auto lum=[&](u32 p){return uint8_t((r(p)*47+g(p)*157+bl(p)*16+128)/256+16);};
            planar[i]=lum(a);planar[i+1]=lum(b);planar[i+W]=lum(c);planar[i+W+1]=lum(d);
            int rr=r(a)+r(b)+r(c)+r(d),gg=g(a)+g(b)+g(c)+g(d),bb=bl(a)+bl(b)+bl(c)+bl(d);
            planar[u+j/2]=128+((-26*rr-86*gg+112*bb+512)>>10);
            planar[u+N/4+j/2]=128+((112*rr-102*gg-10*bb+512)>>10);
        }
    }
    if(fwrite(planar,1,sizeof(planar),stdout)!=sizeof(planar))throw runtime_error("Video encoder closed");
}
int main(int argc,char**argv){
    try{
        if(argc<4)throw runtime_error("render folder stills|mp4 scene [count]");
        root=argv[1];readScript();string mode=argv[2];int idx=stoi(argv[3]);
        if(mode=="stills"){
            string folder=root+"/art/frames";fs::create_directories(folder);
            for(const auto& c:story){
                if(idx!=-1&&c.idx!=idx)continue;
                int f=0;
                if(c.number>0)f=round(c.at("answer")*30+18);
                else if(c.correct>=0)f=round(c.at("solution")*30+20);
                else if(c.key=="start")f=313;
                else if(c.key=="celebrate")f=192;
                else f=c.count/2;
                renderFrame(c.idx,f);
                writeimg(folder+"/"+c.key+".png",frame);
                if(argc>4){
                    int position=round((c.number?c.at("discovery")+1.46f:c.correct>=0?c.at("choose")+.42f:c.key=="start"?1.8f:c.key=="celebrate"?c.dur-3:3.3f)*30);
                    renderFrame(c.idx,position);writeimg(folder+"/"+c.key+"_early.png",frame);
                }
            }
        }else if(mode=="view"){
            if(argc<6)throw runtime_error("invalid frame");renderFrame(idx,stoi(argv[4]));writeimg(argv[5],frame);
        }else if(mode=="mp4"){
            int end=story.at(idx).count;if(argc>4)end=min(end,stoi(argv[4]));
            setvbuf(stdout,nullptr,_IOFBF,1024*1024);
            for(int i=0;i<end;i++){renderFrame(idx,i);outputFrame();}
        }else throw runtime_error("unknown mode");
    }catch(const std::exception& e){cerr<<e.what()<<endl;return 1;}return 0;
}
