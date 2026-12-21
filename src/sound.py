"""Original score for celesta, plucked strings and flute. All effects use local DSP."""
from pathlib import Path
import json, math, hashlib, re, subprocess, wave, time
import numpy as np
from planning import compile_story, save, check

RATE=44100
SR=RATE//2
SPF=RATE//30
PI=np.pi
RNG=np.random.default_rng(3737)


def read_json(path): return json.loads(path.read_text('utf8'))
def write_json(path,obj): path.write_text(json.dumps(obj,ensure_ascii=False,indent=1)+'\n','utf8')
def sha(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()


def wav(path, data, rate=SR):
    with wave.open(str(path),'wb') as f:
        f.setparams((1 if data.ndim==1 else data.shape[1],2,rate,0,'NONE','not compressed'))
        f.writeframes((np.clip(data,-.9999,.9999)*32767).astype('<i2').tobytes())


def samples(seconds):return np.arange(round(SR*seconds),dtype=np.float32)/SR

def noise(duration):return RNG.standard_normal(round(duration*SR)).astype('f')

def filt(x,w):
    y=np.cumsum(np.pad(x,(w//2,w-w//2)),dtype='d');return ((y[w:]-y[:-w])/w).astype('f')

def fade(t,att=.01,release=.05):return np.minimum(1,t/att)*np.minimum(1,(t[-1]-t)/release)

def taper(t):return np.sin(PI*t/t[-1])**2

def hz(n):return 440.0*2**((n-69)/12)

def pan(p):return (math.cos((p+1)*PI/4),math.sin((p+1)*PI/4))

def add(dest,src,start,vol=1,p=0):
    begin=round(start*SR); end=min(len(dest),begin+len(src));skip=max(-begin,0);begin=max(begin,0)
    if end<=begin:return
    a=src[skip:skip+end-begin]
    if dest.ndim==2:
        l,r=pan(p); dest[begin:end,0]+=a*(vol*l); dest[begin:end,1]+=a*(vol*r)
    else:dest[begin:end]+=vol*a


def tone(n,dur,kind='bell'):
    t=samples(dur); ph=2*PI*hz(n)*t
    if kind=='pad':
        signal=.51*np.sin(ph+.18*np.sin(t*9))+.41*np.sin(ph*1.003)+.095*np.sin(ph*2.001)
        return signal*fade(t,.55,.68)
    if kind=='flute':
        ang=ph+.082*np.sin(30*t)
        return (np.sin(ang)+.13*np.sin(ang*2)+.04*np.sin(ang*3))*fade(t,.1,.2)*np.exp(-.6*t)
    if kind=='wood':
        return (np.sin(ph)*np.exp(-4.3*t)+.29*np.sin(2*ph)*np.exp(-8*t)+.18*np.sin(ph*4.01)*np.exp(-24*t))*fade(t,.005,.09)
    if kind=='harp':
        return (np.sin(ph)*np.exp(-2.05*t)+.34*np.sin(2*ph)*np.exp(-4.5*t)+.11*np.cos(3*ph)*np.exp(-9*t))*fade(t,.02,.18)
    return (np.sin(ph)*np.exp(-2.5*t)+.26*np.sin(ph*2.005)*np.exp(-3.8*t)+.14*np.sin(3.02*ph)*np.exp(-6*t)+.10*np.sin(5.1*ph)*np.exp(-11*t))*fade(t,.011,.16)


def chirp(a,b,dur,w=0):
    t=samples(dur); f=a+(b-a)*(t/dur)+w*np.sin(PI*t/dur)
    return np.sin((2*PI/SR)*np.cumsum(f,dtype='d')).astype('f')*taper(t)


def effects_bank(folder):
    folder.mkdir(exist_ok=True,parents=True)
    fx={}
    def make(name,seconds,*notes):
        a=np.zeros(round(seconds*SR),'f')
        for delay,src,vol in notes:add(a,src,delay,vol)
        a/=max(.001,np.abs(a).max())*1.08
        fx[name]=a;wav(folder/(name+'.wav'),a)
    make('sparkle',2.45,*[(i*.105,tone(n,1.75),1-.15*i) for i,n in enumerate([76,83,88,92])])
    make('correct',2.5,*[(i*.155,tone(n,1.9),1-i*.18) for i,n in enumerate([72,76,79,84])])
    make('light',1.6,(0,tone(84,1.5),1),(.07,tone(91,1.45),.39))
    make('bird',2.15,(0,chirp(1990,3420,.19,740),1),(.215,chirp(2410,1700,.19,820),.85),(.7,chirp(2150,2100,.24,850),.7),(.97,chirp(2300,1990,.27,680),.69))
    make('tit',1.4,*[(i*.146,chirp(3000,2050,.127,160),1-i*.05) for i in range(5)])
    t=samples(.28)
    for i in range(3):make('step'+str(i),.28,(0,filt(noise(.28),35)*np.exp(-23*t)*fade(t,.02,.07),1),(.04,chirp(124+15*i,58,.14),.085),(.055,noise(.17)*taper(samples(.17)),.022))
    t=samples(1.94)
    make('purr',1.94,(0,(np.sin(2*PI*104*t)+.61*np.sin(2*PI*157*t)+.28*filt(noise(1.94),4))*(.42+.58*np.sin(2*PI*24.5*t+.52*np.sin(4*t))**2)*fade(t,.38,.48),1))
    make('rooster',1.84,*[(delay,chirp(a,b,dur,95)+.25*chirp(a*2,b*2,dur,190),.8) for delay,a,b,dur in [(0,454,590,.22),(.17,560,630,.32),(.48,540,455,.24),(.67,533,442,.93)]])
    make('peep',1.04,(0,chirp(2160,1730,.19,350),1),(.25,chirp(2030,1650,.16,315),.75),(.51,chirp(2270,1980,.18,370),.75))
    make('wolf',1.75,(0,chirp(232,261,1.55,102)+.23*chirp(464,522,1.55,204),.95))
    make('water_drop',.82,(0,chirp(494,1050,.18,50),.75),(.19,chirp(927,1280,.16,82),.43))
    make('wing',1.3,*[(k*.36,filt(noise(.35),15)*taper(samples(.35)),.8) for k in range(3)])
    make('knock',1,(0,tone(55,.43,'wood'),.86),(.2,tone(63,.48,'wood'),.8))
    make('hop',.74,(0,chirp(290,570,.215,111),.72),(.28,chirp(498,308,.21),.43))
    make('spin',2.2,(0,chirp(498,337,2.12,140),.86),(.02,chirp(996,674,2.12,280),.2))
    make('swish',1.36,(0,filt(noise(.57),5)*taper(samples(.57)),1),(.57,filt(noise(.7),7)*taper(samples(.7)),.85))
    for name,w1,w2 in [('wind',58,177),('brook',7,62),('leaves',3,12)]:
        a=noise(9);t=samples(9);a=(filt(a,w1)-filt(a,w2))*(.73+.16*np.sin(t*3.15)+.11*np.cos(t*7.07))
        if name=='brook':
            for i in range(180):
                n=RNG.uniform(300,1800);add(a,chirp(n,n*1.31,RNG.uniform(.024,.16)),RNG.uniform(0,9),.17)
        make(name,9,(0,a*fade(t,1,1),1))
    return fx


# Two 8-bar themes. Melody voices rest between phrases to leave space for narration.
HARMONY=[(48,55,60,64,67),(43,55,59,62,67),(45,52,57,60,64),(41,53,57,60,65),(48,55,60,64,67),(50,57,62,65,69),(43,55,59,62,67),(48,55,60,64,67),
 (41,53,57,60,65),(48,55,60,64,67),(50,57,62,65,69),(43,55,59,62,67),(45,52,57,60,64),(41,53,57,60,65),(43,55,59,62,67),(48,55,60,64,67)]
TUNE=[(76,79,81,79),(74,71),(72,76,81),(79,77,76,72),(67,72,76),(77,81,77,74),(74,71,67),(72,), (77,81,84,81),(79,76,72),(74,77,81,84),(83,81,79),(81,76,72),(69,72,77),(79,77,74,71),(72,76,79,84)]


def score(folder, plan, fx):
    samples_total=plan['totalFrames']*(SPF//2)
    song=np.zeros((samples_total,2),'f'); ambient=np.zeros((samples_total,2),'f')
    scenes=plan['scenes'];end=samples_total/SR; finale=scenes[-1]['start']/30
    cursor=0; bar=0; ix=0
    while cursor<end-1.8:
        while ix<len(scenes)-1 and cursor>=scenes[ix+1]['start']/30:ix+=1
        s=scenes[ix]; place=s['place']; final=cursor>=finale
        beat=60/(106 if final else [0,84,84,78,87,77,86,85,92,76,85][place]);b=bar%16
        h=HARMONY[b]; melody=TUNE[b]
        if cursor>end-5:h=HARMONY[0];melody=(76,72)
        # sustained strings, bass and arpeggios
        for i,n in enumerate(h[:4]):add(song,tone(n,beat*4+.57,'pad'),cursor,(.086,.074,.062,.05)[i],(-.06,-.45,.22,.45)[i])
        for j in [0,1,2,3,5,6]:
            n=h[([0,2,3,4,1,3,2,4] if b%2 else [0,1,3,2,1,4,2,3])[j]]
            add(song,tone(n,2.28,'harp' if j%3!=0 else 'wood'),cursor+beat*.5*j,.118 if j%2==0 else .072,(-1)**j*.35)
        if final or place==1 or b not in (2,3,8,10,13):
            kind='flute' if (bar//8)%3==1 and not final else 'bell'
            for j,n in enumerate(melody):
                time_in_bar=(0,1.45,2.0,3)[j] if b%2 else (0,1,2,2.56)[j]
                if (bar//16)%3==2 and j==1: n+=-12
                add(song,tone(n,1.94 if kind=='bell' else min(.9,beat*1.13),kind),cursor+beat*time_in_bar,.129 if kind=='bell' else .072,.32*math.sin(b))
        if final:
            for j in range(4):add(song,tone(h[(j+1)%5]+12,.56,'wood'),cursor+(j+.5)*beat,.1,-.38)
        bar+=1;cursor+=beat*4
    for i,n in enumerate((60,64,67,72,76,79,84)):
        add(song,tone(n,3.5,'bell' if i>=3 else 'harp'),end-4+i*.172,.21,-.6+.2*i)
    # Short stereo reflection on the music only.
    for delay,gain in [(.115,.095),(.201,.07),(.35,.03)]:
        off=int(delay*SR)
        for a in range(len(song)-1,off,-SR*5):
            left=max(off,a-SR*5+1);song[left:a+1]+=gain*song[left-off:a-off+1,::-1]
    for pos in np.arange(-5,end,6.4):
        add(ambient,fx['wind'],pos,.048,math.sin(pos)*.42)
        add(ambient,fx['leaves'],pos+1,.026,math.cos(pos)*.59)
    for si,s in enumerate(scenes):
        start=s['start']/30; duration=s['frames']/30; k=s['key']; loc=s['place'];letter=s.get('letter')
        cues={b['role']:b['start']/30 for b in s['beats']}
        def put(key,at,level,p=0):add(ambient,fx[key],at,level,p)
        if loc in (4,5) or letter=='А':
            for pos in np.arange(start-.75,start+duration-2,7.6): put('brook',pos,.079 if loc==4 else .041,.39)
        if k in ('flight','return'):
            put('wind',start,.103,-.45);put('wind',start+duration/2,.087,.4)
        if loc not in (8,9) and (si%3 or si==0):put('bird' if si%2==0 else 'tit',start+.24,.048,(-1)**si*.62)
        if k=='start':
            put('knock',start+2.8,.059,.38);put('sparkle',start+.45,.098);put('wing',cues['gate']+.82,.05)
        if letter:
            put('sparkle',cues['reveal']+.01,.061,-.02)
            put('light',cues['spark']-.09,.072,.19)
            if letter not in 'ЪЫЬЭЮЯ':
                for j in range(4):put('step'+str(j%3),start+.14+j*.342,.117,-.43+.047*j)
            anim={'А':'wing','Б':'knock','В':'wolf','Е':'water_drop','Ё':'swish','З':'hop','К':'purr','П':'rooster','Ц':'peep','Щ':'swish','Ю':'spin','Я':'knock','Р':'water_drop','У':'water_drop','Х':'knock','Ч':'step1','Ф':'light','Ш':'swish'}
            if letter in anim:put(anim[letter],cues.get('guess',start+.08)+.13,.101 if letter in 'КЕЯБ' else .063,.48)
        elif 'solution' in cues:put('correct',cues['solution'],.087,.4*(s['correct']-1))
        if k=='celebrate':
            for i in range(11):add(ambient,tone([60,64,67,72,76,79,84,79,76,79,84][i],1.65),start+.33*i,.087,i*.16-.8)
            put('correct',cues['goodbye']+.38,.111)
        if k in ('start','find_yo','flight','return'):
            at=cues.get('walk',cues.get('settle',cues.get('confirm')))
            for j in range(4):put('step'+str(j%3),at+j*.345,.08,-.18)
    # Speech-keyed ducking with smooth lead-in and release. Added layers stay low during answer pauses too.
    gain=np.ones(plan['totalFrames']+1,dtype='f');sg=np.ones_like(gain)
    for s in scenes:
        for b in s['beats']:
            if 'clip' in b or b['role'] in ('answer','choose','guess'):
                a=b['start'];z=a+b['frames'];l=max(0,a-10);r=min(len(gain),z+14)
                factor=.35 if 'clip' in b else .46
                v=np.r_[np.linspace(1,factor,a-l,endpoint=False),np.full(z-a,factor),np.linspace(factor,1,r-z)]
                gain[l:r]=np.minimum(gain[l:r],v); sg[l:r]=np.minimum(sg[l:r],.53+.47*v)
    for f in range(0,plan['totalFrames'],150):
        a=f*735;b=min(len(song),a+150*735);idx=np.arange(a,b)/735; xp=np.arange(f,f+151)
        for data,slope,scale in [(song,gain,.218),(ambient,sg,.76)]:
            table=slope[f:f+151];g=np.interp(idx,xp[:len(table)],table);g*=np.minimum(1,idx/23)*np.minimum(1,(plan['totalFrames']-idx)/57)
            data[a:b]*=scale*g[:,None].astype('f')
    for name,stem in [('music',song),('effects',ambient)]:
        out=folder/(name+'.flac')
        with subprocess.Popen(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','2','-i','-','-sample_fmt','s16','-compression_level','5',str(out)],stdin=subprocess.PIPE) as proc:
            for a in range(0,len(stem),SR*10):proc.stdin.write(stem[a:a+SR*10].tobytes())
            proc.stdin.close();check(proc.wait()==0,'Ошибка кодирования '+name)
    return song,ambient


def lengths(root):
    _,lines,_=compile_story();info={};durs={};issues=[]
    norm=lambda x:re.sub('[^а-яё]','',x.lower())
    for k,text in lines.items():
        p=root/'voice'/(k+'.wav'); meta=read_json(p.with_suffix('.json'))
        check(meta['text']==text, 'Нужна новая озвучка: '+k)
        check(meta['sha256']==sha(p),'Ошибка контрольной суммы: '+k)
        with wave.open(str(p),'rb') as wf:
            check((wf.getnchannels(),wf.getsampwidth(),wf.getframerate())==(1,2,RATE),'Формат: '+k)
            check(wf.getnframes()==meta['samples'],'Длина: '+k)
            durs[k]=wf.getnframes()/RATE
        if norm(''.join(w['text'] for w in meta['words']))!=norm(text):issues.append(k)
        info[k]=meta
    return durs,info,issues


def srt_time(seconds):
    m=round(seconds*1000);sec=m//1000
    return f'{sec//3600:02}:{sec//60%60:02}:{sec%60:02},{m%1000:03}'


def make_mix(root, plan, meta, song, fx):
    folder=root/'audio'; levels=[];srt=[];lip=[]; voice_rms=[];bg_rms=[]
    with wave.open(str(folder/'mix.wav'),'wb') as mix:
        mix.setparams((2,2,RATE,0,'NONE','not compressed'))
        for s in plan['scenes']:
            n=s['frames']*SPF; voice=np.zeros(n,'f'); echo=voice.copy()
            for beat in s['beats']:
                if 'clip' not in beat:continue
                clip=beat['clip'];m=meta[clip];offset=(beat['start']-s['start'])*SPF
                with wave.open(str(root/'voice'/(clip+'.wav')),'rb') as w:
                    data=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f')/32768
                peak=float(np.abs(data).max());rms=float(np.mean(data**2)**.5)
                check(peak<1.0 and rms>.004,clip+' искажённая или тихая запись')
                data[:200]*=np.linspace(0,1,200);data[-340:]*=np.linspace(1,0,340)
                data*=min(.098/rms,.79/peak)
                voice[offset:offset+len(data)]=data
                start=beat['start']/30;words=m['words']
                if not words: words=[dict(text=m['text'],start=0,end=len(data)/RATE)]
                if s.get('letter')=='Э' and beat['role']=='ask':
                    src=data[:int(min(.95,words[0]['end']+.045)*RATE)]
                    for delay,amount in [(.13,.42),(.71,.22),(1.31,.13)]:
                        index=offset+len(data)+int(delay*RATE);echo[index:index+len(src)]+=src*amount
                if beat['role']=='reveal':s['revealOffset']=max(0,min(.5,words[0]['start']))
                text=beat['speech']
                # Captions never cover answer pauses. Long phrases wrap into two lines.
                if len(text)>42:
                    spaces=[i for i,c in enumerate(text) if c==' ']
                    if spaces:
                        mid=min(spaces,key=lambda i:abs(i-len(text)*.5)-int(text[i-1] in '.?!:')*4)
                        text=text[:mid]+'\n'+text[mid+1:]
                srt.append(f'{len(srt)+1}\n{srt_time(start)} --> {srt_time(start+len(data)/RATE)}\n{text}\n')
                levels.append(dict(clip=clip,rms=round(rms,4),peak=round(peak,4),wordCount=len(words),duration=round(len(data)/RATE,5)))
            # RMS envelope measured from the dry voice, not from music or echoes.
            energy=np.sqrt(np.mean(voice.reshape(-1,SPF)**2,axis=1));env=np.clip((energy-.005)*6.3,0,1)**.7
            env=np.convolve(env,[.19,.58,.23],mode='same');lip.extend(env.round(4).tolist())
            a=s['start']*735;b=a+n//2
            bg=song[a:b]+fx[a:b]; bg_up=np.empty((n,2),'f');bg_up[::2]=bg;bg_up[1:-1:2]=(bg[:-1]+bg[1:])*.5;bg_up[-1]=bg[-1]
            act=energy>.027
            voice_rms.append(np.square(energy[act]).mean());bg_rms.append(np.square(bg_up.reshape(-1,SPF,2)[act]).mean())
            data=bg_up+voice[:,None]+echo[:,None]*np.array([.89,.95],dtype='f')
            check(float(abs(data).max())<.97,s['key']+': превышение уровня')
            mix.writeframes((data*32767).round().astype('<i2').tobytes())
    (root/'edit'/'subtitles.srt').write_text('\n'.join(srt),'utf8')
    (root/'edit'/'mouth.txt').write_text('\n'.join('%.4f'%v for v in lip)+'\n','utf8')
    return dict(clips=levels,frameCount=len(lip),meanVoiceOverBedDb=round(10*math.log10(np.mean(voice_rms)/np.mean(bg_rms)),2),
        minimumSceneVoiceOverBedDb=round(10*math.log10(min(a/b for a,b in zip(voice_rms,bg_rms))),2))


def run(root):
    RNG.bit_generator.state=np.random.default_rng(3737).bit_generator.state
    durs,info,issues=lengths(root)
    edit=root/'edit';edit.mkdir(exist_ok=True);save(edit,durs);write_json(edit/'durations.json',durs)
    plan=read_json(edit/'timeline.json');folder=root/'audio';folder.mkdir(exist_ok=True)
    fx=effects_bank(folder/'instruments'); song,bg=score(folder,plan,fx)
    result=make_mix(root,plan,info,song,bg)
    result['alignmentDifferences']=issues;result['framesPerSecond']=30
    write_json(edit/'timeline.json',plan);write_json(edit/'audio_check.json',result)
    return {k:v for k,v in result.items() if k!='clips'}|dict(validated=len(result['clips']),fx=len(fx),duration=plan['totalFrames']/30)
