"""Make a portable OTIO timeline, with independently editable sample-aligned tracks."""
from pathlib import Path
import argparse, csv, json, re, subprocess, wave
from contextlib import ExitStack, contextmanager
import numpy as np
import opentimelineio as otio
from movie import path_scene
from sound import SR, RATE, SPF, check, read_json, write_json, sha
from planning import tc

TIMELINE='forest.otio'
STEMS=('dialogue_44100.flac','music_44100.flac','effects_44100.flac')


@contextmanager
def flac(path,encode=False):
    command=['ffmpeg','-v','error','-nostdin','-xerror','-threads','1']
    if encode:
        command+=['-y','-f','s16le','-ar',str(RATE),'-ac','2','-i','pipe:0','-c:a','flac','-compression_level','5',str(path)]
    else:
        command+=['-i',str(path),'-f','s16le','-acodec','pcm_s16le','pipe:1']
    with subprocess.Popen(command,stdin=subprocess.PIPE if encode else None,stdout=None if encode else subprocess.PIPE) as proc:
        try:yield proc.stdin if encode else proc.stdout
        finally:
            if encode:proc.stdin.close()
            else:proc.stdout.close()
            check(proc.wait()==0,'Ошибка дорожки: '+path.name)


def stems(root,plan):
    folder=root/'audio';n=0;peaks=[0,0,0]
    # Recreate the dry voice with the same gain and fades used in the master. Preserve the
    # complete sound design (including the echo on Э) and the last quantisation bit as a residual.
    with ExitStack() as stack:
        music=stack.enter_context(flac(folder/'music.flac'))
        mix=stack.enter_context(wave.open(str(folder/'mix.wav'),'rb'))
        pipes=[stack.enter_context(flac(folder/f,True)) for f in STEMS]
        for s in plan['scenes']:
            count=s['frames']*SPF;v=np.zeros(count,'f')
            for b in s['beats']:
                if 'clip' not in b:continue
                with wave.open(str(root/'voice'/(b['clip']+'.wav')),'rb') as w:
                    data=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f')/32768
                peak=float(np.abs(data).max());rms=float(np.mean(data**2)**.5)
                data[:200]*=np.linspace(0,1,200);data[-340:]*=np.linspace(1,0,340);data*=min(.098/rms,.79/peak)
                first=(b['start']-s['start'])*SPF;v[first:first+len(data)]=data
            speech=np.repeat(np.rint(v[:,None]*32767).astype(np.int32),2,axis=1)
            m=np.frombuffer(music.read(count*2),'<i2').reshape(count//2,2).astype(np.int32)
            instrument=np.empty((count,2),dtype=np.int32);instrument[::2]=m
            instrument[1:-1:2]=np.rint(.5*(m[1:]+m[:-1])).astype(np.int32);instrument[-1]=m[-1]
            master=np.frombuffer(mix.readframes(count),'<i2').reshape(count,2).astype(np.int32)
            effects=master-speech-instrument
            for j,a in enumerate([speech,instrument,effects]):
                pk=int(np.abs(a).max());check(pk<32768,'Перегрузка канала '+STEMS[j]);peaks[j]=max(peaks[j],pk)
                pipes[j].write(a.astype('<i2').tobytes())
            n+=count
        check(not music.read(1) and not mix.readframes(1),'Лишние образцы по окончании монтажа')
    return dict(samples=n,peakInt16=peaks)


def verify_stems(root):
    base=root/'audio';count=0
    with ExitStack() as stack:
        master=stack.enter_context(wave.open(str(base/'mix.wav'),'rb'))
        pipes=[stack.enter_context(flac(base/f)) for f in STEMS]
        while buf:=master.readframes(RATE*8):
            a=np.frombuffer(buf,'<i2').astype(np.int32);signal=np.zeros_like(a)
            for pipe in pipes:signal+=np.frombuffer(pipe.read(len(buf)),'<i2')
            check(np.array_equal(a,signal),'Дорожки не складываются в исходный микс')
            count+=len(a)//2
        check(not any(pipe.read(1) for pipe in pipes),'У дорожек разная длина')
    return count


def span(first,length):
    rt=otio.opentime.RationalTime
    return otio.opentime.TimeRange(rt(first,30),rt(length,30))


def make_timeline(root,plan):
    schema=otio.schema;total=plan['totalFrames']
    time=schema.Timeline(name=plan['title'],global_start_time=otio.opentime.RationalTime(0,30))
    videos=schema.Track(name='V1 · Сцены',kind=schema.TrackKind.Video)
    tracks=[schema.Track(name=n,kind=schema.TrackKind.Audio) for n in ('A1 · Бублик','A2 · Музыка','A3 · Звуки леса и эхо')]
    time.tracks.append(videos)
    for t in tracks:time.tracks.append(t)
    def put(track,name,url,start,length,available):
        media=schema.ExternalReference(target_url=url,available_range=span(0,available))
        item=schema.Clip(name=name,media_reference=media,source_range=span(start,length))
        track.append(item);return item
    for i,s in enumerate(plan['scenes']):
        clip=path_scene(root,i,s);label=f"{i+1:02d} · {s['title']}";n=s['frames']
        v=put(videos,label,clip.relative_to(root).as_posix(),0,n,n)
        v.metadata['direction']=s['direction']
        for b in s['beats']:
            mark=b['role'];a=b['start']-s['start'];l=b['frames']
            if 'clip' in b:
                u=put(tracks[0],b['speech'],'audio/'+STEMS[0],b['start'],l,total)
                u.metadata['wav']='voice/'+b['clip']+'.wav'
                if mark=='reveal':
                    pos=a+round(s['revealOffset']*30)
                    v.markers.append(schema.Marker(name=s['pair']+' · '+s['word'],marked_range=span(pos,1),color=schema.MarkerColor.CYAN))
            else:
                tracks[0].append(schema.Gap(source_range=span(0,l)))
                if mark in ('answer','guess','choose'):
                    v.markers.append(schema.Marker(name='Пауза для ответа',marked_range=span(a,l),color=schema.MarkerColor.GREEN))
        for j in (1,2):put(tracks[j],label,'audio/'+STEMS[j],s['start'],n,total)
    otio.adapters.write_to_file(time,str(root/TIMELINE))


def verify_timeline(root,plan):
    t=otio.adapters.read_from_file(str(root/TIMELINE));expected=plan['totalFrames']
    check(len(t.tracks)==4 and int(t.duration().rescaled_to(30).value)==expected,'Шкала OTIO')
    counts=[];marks=0;refs=set()
    for i,tr in enumerate(t.tracks):
        check(int(tr.duration().rescaled_to(30).value)==expected,'Длительность дорожки '+str(i))
        clips=[k for k in tr if isinstance(k,otio.schema.Clip)]
        counts.append(len(clips))
        for c in clips:
            marks+=len(c.markers);name=c.media_reference.target_url
            check(not Path(name).is_absolute() and '..' not in Path(name).parts and (root/name).is_file(),'Потеряна ссылка '+name)
            refs.add(name)
            if i==0:
                check(c.source_range.start_time.value==0,'Начальный кадр клипа')
            else:
                check(c.range_in_parent().start_time==c.source_range.start_time,'Неверное начало дорожки '+str(i))
    n=len(plan['scenes']);k=sum('clip' in b for s in plan['scenes'] for b in s['beats'])
    check(counts==[n,k,n,n] and len(refs)==n+3,'Состав OTIO')
    return dict(trackClips=counts,frames=expected,markers=marks,mediaFiles=len(refs))


def run(root):
    plan=read_json(root/'edit/timeline.json');parts=stems(root,plan)
    check(parts['samples']==verify_stems(root)==plan['totalFrames']*SPF,'Длина аудио')
    make_timeline(root,plan);data=verify_timeline(root,plan)
    with (root/'edit/cue-sheet.tsv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f,delimiter='\t');w.writerow(['Сцена','Заголовок','Начало','Конец без последнего кадра','Кадров','Роль','Реплика','Файл'])
        for i,s in enumerate(plan['scenes']):
            for b in s['beats']:
                w.writerow([i+1,s['title'],tc(b['start']),tc(b['start']+b['frames']),b['frames'],b['role'],b.get('speech',''),('voice/'+b['clip']+'.wav') if 'clip' in b else ''])
    result=dict(**data,**parts,matchPCM=True,trackHashes={name:sha(root/'audio'/name) for name in STEMS},timeline=sha(root/TIMELINE))
    (root/'qc').mkdir(exist_ok=True);write_json(root/'qc/editor.json',result)
    return result


if __name__=='__main__':
    base=Path(__file__).resolve().parents[1]
    ap=argparse.ArgumentParser(description='Подготовить OTIO для нового монтажа в work или проверить оригинал');ap.add_argument('--verify',action='store_true')
    if ap.parse_args().verify:print(verify_timeline(base,read_json(base/'edit/timeline.json')),verify_stems(base))
    else:print(run(base/'work'))
