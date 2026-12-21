"""Separately editable type layer. No generative text is used."""
from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageChops
from pathlib import Path
from functools import lru_cache
import numpy as np
import json
from story import LETTERS

VOWELS='АЕЁИОУЫЭЮЯ'
INK='#173354'
CREAM='#fff9dd'
WARM=('#ff9262','#f33138','#9b1336','#6a1737')
COOL=('#4fecec','#007ed5','#005185','#00345c')
SPECIAL=('#dba0ff','#9444dd','#653595','#402760')
GOLD=('#ffef91','#ffbb1d','#dd671e','#7d321c')


def color(letter):return WARM if letter in VOWELS else SPECIAL if letter in 'ЬЪ' else COOL


def mask_for(font,txt,stroke=0):
    l,t,r,b=font.getbbox(txt,stroke_width=stroke)
    m=Image.new('L',(r-l+4,b-t+4));ImageDraw.Draw(m).text((2-l,2-t),txt,font=font,stroke_width=stroke,fill=255)
    return m


@lru_cache(maxsize=38)
def face(filename,size):
    font=ImageFont.truetype(str(filename),size)
    if font.get_variation_axes():font.set_variation_by_axes([950])
    return font


def to_rgb(c):return tuple(bytes.fromhex(c[1:]))

def gradient(size,a,b):
    w,h=size;f=np.linspace(0,1,h,dtype='f')[:,None,None];f=(1-np.cos(f*3.14159))/2
    g=np.uint8((1-f)*np.array(to_rgb(a))+f*np.array(to_rgb(b)))
    return Image.fromarray(g).resize((w,h)).convert('RGBA')


def silhouette(pic,mask,col,offset=(0,0),blur=0,density=255):
    if blur:mask=mask.filter(ImageFilter.GaussianBlur(blur))
    if density<255:mask=mask.point(lambda x:x*density//255)
    layer=Image.new('RGBA',mask.size,col);layer.putalpha(mask)
    pic.alpha_composite(layer,offset)


def jelly(font_path,text,palette,width,height,pt=310,flat=False):
    f=face(font_path,pt)
    stroke=round(pt*.034);ext=round(pt*.048);m=round(pt*.2)
    l,t,r,b=f.getbbox(text,anchor='ls');w=r-l+2*m;h=b-t+2*m
    pos=(m-l,m-t)
    def layer(st,dx=0,dy=0):
        mask=Image.new('L',(w,h));ImageDraw.Draw(mask).text((pos[0]+dx,pos[1]+dy),text,anchor='ls',font=f,fill=255,stroke_width=st);return mask
    result=Image.new('RGBA',(w,h));offset=ext//2
    outline=ImageChops.lighter(layer(stroke),layer(stroke,offset,ext))
    silhouette(result,outline,'#281535',(2,ext),blur=pt*.026,density=130)
    silhouette(result,outline,palette[-1],(0,max(2,stroke//3)))
    silhouette(result,outline,CREAM)
    if flat:
        silhouette(result,layer(0),palette[1])
    else:
        for y in range(ext,-1,-2):silhouette(result,layer(1,y//2,y),palette[2])
        front=layer(0);ink=Image.new('RGBA',result.size)
        ink.paste(gradient((w,b-t),palette[0],palette[1]),(0,m));ink.putalpha(front);result.alpha_composite(ink)
        highlight=ImageChops.subtract(front,layer(0,1,max(2,pt//45)).filter(ImageFilter.GaussianBlur(max(1,pt*.006))))
        silhouette(result,highlight,'#fffbea',density=145)
        edge=ImageChops.subtract(front,layer(0,-1,-max(2,pt//45)))
        silhouette(result,edge,palette[2],density=81)
    result=result.crop(result.getbbox());s=min(width/result.width,height/result.height)
    return result.resize((max(1,round(result.width*s)),max(1,round(result.height*s))),Image.Resampling.LANCZOS)


def word_shape(font_path,word,idx,limit=634):
    f=face(font_path,134);pad=48
    run=[f.getlength(char) for char in word];w=round(sum(run)+2*pad);h=250
    base=Image.new('RGBA',(w,h));layer=Image.new('L',(w,h));x=pad
    marks=[]
    for j,c in enumerate(word):
        m=Image.new('L',(w,h));d=ImageDraw.Draw(m);d.text((x,160),c,anchor='ls',font=f,fill=255)
        ImageDraw.Draw(layer).text((x,160),c,anchor='ls',font=f,fill=255,stroke_width=11)
        marks.append(m);x+=run[j]
    silhouette(base,layer,'#3b1c2a',(2,11),blur=10,density=155)
    silhouette(base,layer,'#734728',(0,5));silhouette(base,layer,'#fff9e5')
    for i,m in enumerate(marks):
        silhouette(base,m,('#cf2235' if word[i] in VOWELS else '#8031c2' if word[i] in 'ЬЪ' else '#0074c4') if i==idx else INK)
    base=base.crop(base.getbbox());scale=min(limit/base.width,144/base.height,.87)
    return base.resize((round(base.width*scale),round(base.height*scale)),Image.Resampling.LANCZOS)


def run(root):
    f=str(root/'fonts'/'Nunito.ttf');test=face(f,110)
    glyphs=[bytes(test.getmask(c)) for c in LETTERS+LETTERS.lower()];missing=bytes(test.getmask(chr(0x10ffff)))
    if any(not q or q==missing for q in glyphs) or len(set(glyphs))<61:raise RuntimeError('Кириллица не поддерживается данным шрифтом')
    folder=root/'art'/'type';folder.mkdir(parents=True,exist_ok=True)
    manifest={}
    def emit(key,im,caption):
        im.save(folder/(key+'.png'));manifest[key]=[caption,im.width,im.height]
    plan=json.loads((root/'edit'/'timeline.json').read_text())
    for s in plan['scenes']:
        if 'letter' not in s:continue
        l=s['letter'];i=LETTERS.index(l)+1;pal=color(l)
        # Keep lower case at the same baseline and true relative size.
        emit(f'pair{i}',jelly(f,s['pair'],pal,570,338,370),s['pair'])
        emit(f'word{i}',word_shape(f,s['word'],s['highlight']),s['word'])
        if s['contrast']:emit(f'before{i}',word_shape(f,s['contrast'],-1,410),s['contrast'])
        if l in 'АБВЕЁГЛМК':emit(f'one{i}',jelly(f,l,COOL,221,245),l)
    for key,text,pal,w,h in [('main','Волшебная прогулка',GOLD,1480,205),('forest','по лесу',COOL,780,223),('sub','изучаем русский алфавит',(CREAM,INK,INK,INK),1050,112),('end','До новой встречи!',GOLD,920,149),('ask','Найди букву',(CREAM,INK,INK,INK),760,128),('recall','Кто мурлыкал?',COOL,910,125),('lisi','Лиса',GOLD,461,128),('nice','Верно!',GOLD,502,117),('find_g','Что начинается на Г?',COOL,982,126),('light','Все 33 огонька!',GOLD,838,148),('sign28','твёрдый знак',(CREAM,INK,INK,INK),547,82),('sign30','мягкий знак',(CREAM,INK,INK,INK),539,82),('short','и краткое',(CREAM,INK,INK,INK),402,84)]:
        emit(key,jelly(f,text,pal,w,h,pt=154,flat=(pal[1]==INK)),text)
    (folder/'type.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=1),'utf8')
    from picture import sheet
    sheet([folder/f'pair{i}.png' for i in range(1,34)],folder/'alphabet.jpg',256,6,140,background='#77b087')
    return dict(textures=len(manifest),glyphs=len(glyphs))
