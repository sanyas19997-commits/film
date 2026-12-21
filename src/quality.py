"""End-to-end checks of the exported master, not just the source assets."""
import json, math, re, subprocess, sys, time, wave
from pathlib import Path
import numpy as np
from PIL import Image,ImageOps,ImageDraw
from sound import check, read_json, write_json, sha
from movie import VIDEO
from finish import inspect_movie, FPS, SR

W,H=320,180


def context(root, movie=None, folder=None):
    out=folder or root/'qc';out.mkdir(exist_ok=True,parents=True)
    plan=read_json(root/'edit/timeline.json');file=movie or root/VIDEO
    digest=sha(file)
    if movie is None:check(digest==read_json(root/'edit/media.json')['sha256'],'Изменился файл фильма')
    return file,plan,out,digest


def ff(path):
    return ['ffmpeg','-hide_banner','-nostdin','-loglevel','error','-xerror','-threads','1',
            '-filter_threads','1','-err_detect','explode','-i',str(path)]


def captions(text):
    out=[]
    def stamp(tc):
        h,m,s,ms=map(int,re.split('[:,]',tc));return ((h*60+m)*60+s)*1000+ms
    for para in re.split(r'\n\s*\n',text.replace('\r','').strip()):
        seq,t,*words=para.splitlines()
        a,b=t.split(' --> ');out.append((int(seq),stamp(a),stamp(b),' '.join(' '.join(words).split())))
    return out


def compare_audio(root,movie=None,folder=None):
    file,plan,out,digest=context(root,movie,folder)
    raw=subprocess.check_output(ff(file)+['-map','0:s:0','-f','srt','pipe:1']).decode('utf8')
    subs=captions(raw);expected=captions((root/'edit/subtitles.srt').read_text('utf8'))
    check(len(subs)==len(expected),'Число субтитров')
    for a,b in zip(subs,expected):
        check(a[0]==b[0] and a[3]==b[3] and max(abs(a[1]-b[1]),abs(a[2]-b[2]))<=2,'Расхождение субтитров: '+str((a,b)))
    records=[];peak=0;energy=0;length=0;over=0;sp=SR//FPS;pauses=[]
    # The decoder may return the tail of its last padded AAC packet. Do not insert or remove samples in the comparison.
    with wave.open(str(root/'audio/mix.wav'),'rb') as wav,subprocess.Popen(ff(file)+['-map','0:a:0','-f','f32le','-acodec','pcm_f32le','pipe:1'],stdout=subprocess.PIPE) as proc:
        for scene in plan['scenes']:
            n=scene['frames']*sp
            packet=proc.stdout.read(n*8);check(len(packet)==n*8,'Оборван AAC в '+scene['key'])
            decoded=np.frombuffer(packet,'<f4').reshape(n,2)
            original=np.frombuffer(wav.readframes(n),'<i2').reshape(n,2).astype(np.float32)/32768
            check(np.isfinite(decoded).all(),'Повреждённые сэмплы')
            peak=max(peak,float(np.abs(decoded).max()));energy+=float(np.sum(decoded**2,dtype='d'));length+=n
            over+=int(np.count_nonzero(abs(decoded)>=1))
            for b in scene['beats']:
                a=(b['start']-scene['start'])*sp;z=a+b['frames']*sp
                x=decoded[a:z].mean(axis=1);y=original[a:z].mean(axis=1)
                rms=lambda sig:float(np.sqrt(np.mean(sig*sig,dtype='d')))
                if 'clip' in b:
                    with wave.open(str(root/'voice'/(b['clip']+'.wav')),'rb') as w:
                        dry=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f')/32768
                    check(rms(dry)>.003 and np.max(abs(dry))<1,b['clip']+': WAV')
                    corr=lambda xx,yy:float(np.mean(xx*yy,dtype='d')/(rms(xx)*rms(yy)+1e-14))
                    match=corr(x,y);speech=corr(x[:len(dry)],dry)
                    check(match>.96 and speech>.88,f"Речь не на месте: {b['clip']} {match} {speech}")
                    records.append(dict(clip=b['clip'],mixCorrelation=round(match,6),wavCorrelation=round(speech,6),rms=round(rms(x),6)))
                elif b['role'] in ('choose','answer','guess'):
                    pauses.append(dict(scene=scene['key'],role=b['role'],frames=b['frames'],rms=round(rms(x),6)))
        leftover=proc.stdout.read();check(proc.wait()==0 and len(leftover)<1024*8,'Длительность AAC')
    check(peak<1 and over==0 and len(records)==len(expected) and length==sp*plan['totalFrames'],'Пик или длительность AAC')
    # Confirm both independently editable stems also decode completely, at half the final sampling rate.
    stems={}
    for name in ('music','effects'):
        f=root/'audio'/(name+'.flac');nbytes=0
        with subprocess.Popen(ff(f)+['-map','0:a:0','-f','s16le','pipe:1'],stdout=subprocess.PIPE) as proc:
            while block:=proc.stdout.read(1048576):nbytes+=len(block)
            check(proc.wait()==0 and nbytes==length*2,name+': длина исходной дорожки')
        stems[name]={'samplesPerChannel':nbytes//4,'sha256':sha(f)}
    summary=dict(sha256=digest,decodedSamplesPerChannel=length,checkedRecordings=len(records),pauseCount=len(pauses),subtitleCount=len(subs),
        minMixCorrelation=min(r['mixCorrelation'] for r in records),minVoiceCorrelation=min(r['wavCorrelation'] for r in records),
        aacPeakDbfs=round(20*math.log10(peak),2),aacRmsDbfs=round(10*math.log10(energy/(2*length)),2),clippedSamples=over,
        paddingSamples=len(leftover)//8,stems=stems)
    write_json(out/'sound.json',dict(**summary,segments=records,pauses=pauses))
    return summary


def frame_refs(plan):
    refs={};extras={};tasks=[]
    for i,s in enumerate(plan['scenes']):
        base=s['start'];key=s['key'];marks={b['role']:b['start'] for b in s['beats']}
        if s.get('letter'):
            a=marks['answer']+18;b=marks['discovery']+44
            # There is one extra on-screen light in the last part of every lesson.
            extras[marks['spark']+19]=('lights',i)
            extras[marks['reveal']+round(s['revealOffset']*FPS)+15]=('reveal',i)
        elif 'correct' in s:
            a=marks['solution']+20;b=marks['choose']+13
            tasks.extend([(marks['choose']+26,'choice'),(marks['solution']+26,'solution')])
        elif key=='start':a=base+313;b=base+54
        elif key=='celebrate':a=base+192;b=base+s['frames']-90
        else:a=base+(s['frames']//2);b=base+99
        refs[a]=(i,key);refs[b]=(i,key+'_early')
    return refs,extras,tasks


def contact(out,name,items,cols=3):
    grid=Image.new('RGB',(W*cols,H*math.ceil(len(items)/cols)),(241,240,214))
    for i,img in enumerate(items):grid.paste(img,(W*(i%cols),H*(i//cols)))
    grid.save(out/(name+'.jpg'),quality=87,optimize=True)


def motion(root,movie=None,folder=None):
    start=time.monotonic();file,plan,out,digest=context(root,movie,folder)
    refs,extra,tasks=frame_refs(plan);test_frames={f for f,_ in tasks};frames=plan['totalFrames'];scenes=plan['scenes']
    join={s['start'] for s in scenes[1:]};seen={};gallery={};previews={};task_images={};review=[]
    hard=[];black=[];freezes=[];motion=[];fingerprint=None;longest=0;still=0;darkest=255.;brightest=0.;border=[]
    cmd=ff(file)+['-map','0:v:0','-an','-sn','-dn','-vf',f'scale={W}:{H}:flags=bilinear:in_color_matrix=bt709:in_range=tv:out_range=pc,format=rgb24',
                  '-fps_mode','passthrough','-threads','1','-c:v','rawvideo','-pix_fmt','rgb24','-f','rawvideo','pipe:1']
    # Single sequential decode from the first to the very last picture; output downscaled only for measurements.
    with subprocess.Popen(cmd,stdout=subprocess.PIPE,bufsize=1048576) as proc:
        f=0
        while True:
            buf=proc.stdout.read(W*H*3)
            if not buf:break
            check(len(buf)==W*H*3,'Неполный кадр '+str(f))
            rgb=np.frombuffer(buf,np.uint8).reshape(H,W,3)
            points=rgb[1::2,1::2].astype(np.int16)
            mean=float(points.mean());darkest=min(mean,darkest);brightest=max(mean,brightest)
            if mean<7 or mean>250:black.append(f)
            delta=0 if fingerprint is None else float(abs(points-fingerprint).mean());fingerprint=points;motion.append(delta)
            if f>0 and delta<.09:
                still+=1;longest=max(longest,still)
                if still==15:freezes.append(f-still)
            else:still=0
            if f in join:border.append(round(delta,3))
            if delta>22:hard.append([f,round(delta,3)])
            if f in refs:
                i,key=refs[f];im=Image.frombytes('RGB',(W,H),buf);gallery[key]=im
                with Image.open(root/'art/frames'/(key+'.png')) as img:
                    original=np.asarray(img.convert('RGB').resize((W,H),Image.Resampling.BILINEAR),dtype=np.int16)
                mae=float(abs(rgb-original).mean());seen[key]=round(mae,4)
                review.append({'scene':i+1,'key':key,'frame':f,'maeRgb':seen[key]})
            if f in extra:
                grp,idx=extra[f];previews.setdefault(grp,[]).append(Image.frombytes('RGB',(W,H),buf))
            if f in test_frames:task_images[f]=Image.frombytes('RGB',(W,H),buf)
            if f in {0,frames-1}:gallery[str(f)]=Image.frombytes('RGB',(W,H),buf)
            f+=1
        check(proc.wait()==0,'Декодер не дочитал MP4')
    check(f==frames and len(join)==len(border),'Число декодированных кадров/стыков: '+str((f,len(border))))
    check(len(seen)==len(refs)==2*len(scenes),'Пропущена контрольная сцена')
    by_shot=[];d=np.array(motion)
    for s in scenes:
        a=s['start'];b=s['start']+s['frames']; m=d[a+14:b-14]
        by_shot.append(dict(key=s['key'],frames=s['frames'],meanDelta=round(float(m.mean()),4),maxDelta=round(float(m.max()),4)))
    sample=[gallery['0']]+[gallery[s['key']] for s in scenes]+[gallery[str(frames-1)]]
    contact(out,'master_first_last',[sample[0],gallery['start'],gallery['celebrate'],sample[-1]],2)
    letters=[gallery[s['key']] for s in scenes if 'letter' in s]
    for i in range(3):contact(out,'lessons_'+str(i+1),letters[i*11:(i+1)*11])
    for name,imgs in previews.items():
        for i in range(3):contact(out,name+'_'+str(i+1),imgs[i*11:(i+1)*11])
    contact(out,'games',[task_images[f] for f,k in tasks],2)
    summary=dict(sha256=digest,decodedFrames=f,transitions=len(border),blackOrBlankFrames=len(black),
          brightnessRange=[round(darkest,2),round(brightest,2)],freezeCount=len(freezes),longestNearStillInterval=longest,
          largestFrameDelta=round(max(motion),3),largestJoinDelta=max(border),abruptChanges=len(hard),
          referenceFramesCompared=len(seen),maxReferenceError=max(seen.values()),minSceneMotion=min(r['meanDelta'] for r in by_shot),
          elapsedSeconds=round(time.monotonic()-start,2))
    print(json.dumps(dict(**summary,suspectFrames=hard[:8],worstMatches=sorted(seen.items(),key=lambda x:-x[1])[:3])),file=sys.stderr)
    check(not black and not hard and not freezes and max(seen.values())<8 and summary['minSceneMotion']>.1,'Проверьте журнал кадров')
    write_json(out/'picture.json',dict(**summary,framesCompared=review,scenes=by_shot,joinDelta=border,
        sampling='All frames decoded; 320x180 RGB, alternate-pixel mean delta. Near still: <0.09 for 15 intervals. Abrupt: mean change >22.'))
    return summary
