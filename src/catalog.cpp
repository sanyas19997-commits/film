#include "props.h"
int main(int argc,char** argv){
    if(argc<2)return 1;root=argv[1];fs::create_directories(root+"/art/objects");
    for(int i=1;i<35;i++){
        reset();
        if(i==34){T m=stage(960,1010,0,.92f,.07f);balloon(m,4.95f);basket(m);}
        else {
            Size b=sizes[i];float scale=min(2.8f,min(1400/b.width,840/b.height));
            T model=stage(960,540+b.center*scale,0,scale,.127f).ry(-.163f);
            float time=i==28?3.14f:((i==1||i==9)?4.67f:5.36f);
            object(model,i,time,.33f);
            if(i==22)for(int j=0;j<N;j++)if(depth[j]<-9999)frame[j]=0;
        }
        contact();writeimg(root+"/art/objects/obj"+to_string(i)+".png",frame);
    }
}
