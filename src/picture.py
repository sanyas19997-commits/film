from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import os, json, subprocess, time, platform, shutil

BASE=Path(__file__).resolve().parent

def cc(target):
    output=BASE/('run_'+target)
    if not output.exists() or any(p.stat().st_mtime_ns>output.stat().st_mtime_ns for p in [*BASE.glob('*.h'),BASE/(target+'.cpp')]):
        args=['g++','-std=c++17','-O3','-ffast-math','-fno-math-errno']
        if platform.machine() in ['x86_64','AMD64']:args.append('-march=native')
        subprocess.run([*args,str(BASE/(target+'.cpp')),'-lpng','-o',str(output)],check=True)
    return str(output)


def sheet(paths,out,w=480,columns=3,h=None,background='#f3f0dc',labels=None):
    if not h:h=round(w*9/16)
    dh=h+(24 if labels else 0)
    pic=Image.new('RGB',(w*columns,dh*((len(paths)+columns-1)//columns)),background)
    draw=ImageDraw.Draw(pic)
    for i,p in enumerate(paths):
        im=Image.open(p).convert('RGBA');im.thumbnail((w,h),Image.Resampling.LANCZOS)
        x=i%columns*w;y=i//columns*dh
        pic.paste(im,(x+(w-im.width)//2,y+(h-im.height)//2),im)
        if labels:draw.text((x+6,y+h+1),str(labels[i]),'#241733')
    pic.save(out,quality=93)


def catalog(root):
    subprocess.run([cc('catalog'),str(root)],check=True)
    path=root/'art'/'objects';paths=[];clips=[]
    for i in range(1,35):
        f=path/f'obj{i}.png';im=Image.open(f).convert('RGBA');l,t,r,b=im.getbbox()
        if l==0 or r==1920 or t==0 or b==1080:clips.append(i)
        im=im.crop((l-7,t-7,r+7,b+7));im.save(f);paths.append(f)
    sheet(paths,path/'objects.jpg',247,6,244,background='#b8e2cc')
    return {'objects':len(paths),'clipped':clips}


def sets(root):
    from PIL import ImageFilter,ImageEnhance
    subprocess.run([cc('sets'),str(root)],check=True)
    folder=root/'art'/'sets';paths=[]
    for i in range(1,15):
        path=folder/f'set{i}.png'
        with Image.open(path) as img:
            im=img.convert('RGB'); near=im.filter(ImageFilter.GaussianBlur(.85));far=im.filter(ImageFilter.GaussianBlur(2.6))
            mask=Image.linear_gradient('L').resize((1920,1080)).point(lambda v:max(0,min(255,(v-96)*2.6)))
            im=Image.composite(near,far,mask);im=ImageEnhance.Color(im).enhance(.98); im.save(path,compress_level=3)
        paths.append(path)
    edge=folder/'leaves.png'; src=Image.open(edge).convert('RGBa').filter(ImageFilter.GaussianBlur(2.35)).convert('RGBA');src.save(edge)
    sheet(paths+[edge],folder/'world.jpg',451,3)
    return {'sets':len(paths),'rendered':sum(p.stat().st_size for p in paths)}


def portraits(root):
    path=root/'art'/'characters';path.mkdir(parents=True,exist_ok=True)
    p=subprocess.run([cc('portraits'),str(path)],capture_output=True,text=True,check=True)
    paths=[]
    for f in sorted(path.glob('bublik_*.png')):
        im=Image.open(f).convert('RGBA');bbox=im.getbbox()
        pad=8
        im=im.crop((bbox[0]-pad,bbox[1]-pad,bbox[2]+pad,bbox[3]+pad)); im.save(f);paths.append(f)
    sheet(paths,path/'reference.jpg',360,5,465)
    return {'poses':len(paths),'render':p.stdout.strip()}
