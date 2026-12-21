"""Render clips one at a time so long jobs can resume without redoing other clips."""
from pathlib import Path
import json, os, subprocess, time, hashlib
import picture
from sound import read_json,write_json,sha,check
from story import LETTERS,OBJECTS

BASE=Path(__file__).resolve().parent
VIDEO='volshebny_alphabet_forest.mp4'
ARCHIVE='volshebny_les_alphabet_project.zip'


def path_scene(root,i,c):return root/'scenes'/(f"{i+1:02d}_"+c['key']+'.mp4')


def script(root):
    plan=read_json(root/'edit'/'timeline.json');lines=[]
    check(plan['timing']=='measured','Требуется пересчёт по WAV')
    for i,s in enumerate(plan['scenes']):
        k=s['key'];n=LETTERS.index(s['letter'])+1 if 'letter' in s else 0
        target=LETTERS.index(s['target'])+1 if 'target' in s else 0
        choices=[LETTERS.index(w)+1 if len(w)==1 else 101+OBJECTS.index(w) for w in s.get('options',[])] or [0,0,0]
        setting={'letter_01':11,'recall_k':12,'recall_l':12,'flight':14,'return':14}.get(k,13 if n in (24,25,26,27) else s['place'])
        marks={b['role']:(b['start']-s['start'])/30 for b in s['beats']}
        if n: marks['reveal']+=s['revealOffset']
        line=[i,k,n,s['place'],setting,s['start'],s['frames'],s['lightsBefore'],s.get('correct',-1),target,*choices]
        for key,timecode in marks.items():line.extend([key,round(timecode,6)])
        lines.append(' '.join(map(str,line)))
    (root/'edit'/'film.txt').write_text('\n'.join(lines)+'\n','utf8')
    return plan


def stills(root,opt):
    plan=script(root);scene=int(opt.get('scene',-1));t0=time.monotonic();start=picture.cc('render')
    folder=root/'art'/'frames';folder.mkdir(exist_ok=True,parents=True)
    if 'frame' in opt:
        if not 0<=scene<len(plan['scenes']):raise ValueError('scene')
        frame=int(opt['frame']);check(0<=frame<plan['scenes'][scene]['frames'],'frame')
        path=folder/f'view{scene}_{frame}.png'
        subprocess.run([start,str(root),'view',str(scene),str(frame),str(path)],check=True)
        return {'view':path.name}
    subprocess.run([start,str(root),'stills',str(scene),'both'],check=True)
    scenes=plan['scenes']
    for suffix in ['', '_early']:
        for batch in range(3):
            group=scenes[batch*14:(batch+1)*14]
            paths=[folder/(s['key']+suffix+'.png') for s in group]
            if all(p.exists() for p in paths):picture.sheet(paths,folder/f'selection{batch}{suffix}.jpg',472,3)
    return {'poses':2*(1 if scene!=-1 else len(scenes)),'seconds':round(time.monotonic()-t0,2)}


def probe(path):
    return json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_format','-of','json',str(path)]))


def revision(root):
    # The two sides of a dissolve depend on neighbouring cues, so use one project revision.
    files=sorted([*BASE.glob('*.h'),BASE/'render.cpp',BASE/'film.json',BASE/'movie.py'])
    files += [root/'edit'/n for n in ('film.txt','mouth.txt','timeline.json')]
    files += sorted((root/'art'/'type').glob('*.png'))+sorted((root/'art'/'sets').glob('*.png'))
    files.append(root/'audio'/'mix.wav')
    stamp=hashlib.sha256()
    for p in files:stamp.update((p.name+' '+sha(p)+'\n').encode('utf8'))
    return stamp.hexdigest()


def current(path,rev,frames):
    tag=path.with_suffix('.json')
    if not path.is_file() or not tag.is_file():return False
    info=read_json(tag)
    return (info['revision']==rev and info['frames']==frames and info['size']==path.stat().st_size
            and info['sha256']==sha(path))


def encode(root,opt):
    start=time.monotonic();plan=read_json(root/'edit'/'timeline.json');scenes=plan['scenes']
    check(plan['timing']=='measured' and plan['fps']==30, 'Сначала выполните пересчёт по WAV')
    rev=revision(root)
    indices=opt.get('indices',list(range(len(scenes))))
    if not all(isinstance(i,int) and 0<=i<len(scenes) for i in indices):raise ValueError('indices')
    (root/'scenes').mkdir(exist_ok=True)
    program=picture.cc('render'); preset=read_json(BASE/'film.json')
    results=[];benchmark=opt.get('benchmark',False);total=0
    for i in indices:
        s=scenes[i];dest=path_scene(root,i,s)
        if benchmark:dest=root/'sample.mp4'
        if not opt.get('redo') and not benchmark and current(dest,rev,s['frames']):continue
        if results and time.monotonic()-start>opt.get('budget',155):break
        output=dest.with_suffix('.rendering.mp4')
        ticks=min(s['frames'],int(benchmark)) if benchmark else s['frames'];t=time.monotonic()
        cmd=[program,str(root),'mp4',str(i),str(ticks)]
        ff=['ffmpeg','-hide_banner','-v','error','-y','-threads','1','-f','rawvideo','-pixel_format','yuv420p','-video_size','1920x1080','-framerate','30','-i','pipe:0','-an','-c:v','libx264','-threads','1','-fps_mode','cfr','-profile:v','high','-level:v','4.1','-preset',preset['preset'],'-crf',str(preset['crf']),'-x264-params','keyint=90:min-keyint=30:scenecut=26:ref=2:aq-mode=1:aq-strength=0.75','-color_range','tv','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-video_track_timescale','90000','-map_metadata','-1',str(output)]
        with subprocess.Popen(cmd,stdout=subprocess.PIPE) as render:
            with subprocess.Popen(ff,stdin=render.stdout) as enc:
                render.stdout.close();encoder_status=enc.wait()
            if render.wait()!=0 or encoder_status:raise RuntimeError('Ошибка рендера: '+s['key'])
        vid=probe(output)['streams'][0];check(int(vid['nb_frames'])==ticks and vid['width']==1920 and vid['height']==1080 and vid['avg_frame_rate']=='30/1' and vid['codec_name']=='h264','Неверный формат видео')
        output.replace(dest)
        if not benchmark:
            write_json(dest.with_suffix('.json'),dict(revision=rev,frames=ticks,size=dest.stat().st_size,sha256=sha(dest)))
        elapsed=time.monotonic()-t;total+=ticks
        results.append(dict(i=i,frames=ticks,bytes=dest.stat().st_size,seconds=round(elapsed,2),fps=round(ticks/elapsed,2)))
        if benchmark:break
    pending=[i for i,s in enumerate(scenes) if not path_scene(root,i,s).is_file()]
    return dict(results=results,totalFrames=total,remaining=pending,seconds=round(time.monotonic()-start,2))
