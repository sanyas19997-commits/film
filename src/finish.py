"""Verify all component tracks, make a portable edit list, and mux one continuous film."""
import hashlib, json, re, subprocess, wave
from pathlib import Path
from fractions import Fraction
from collections import Counter
import numpy as np
import movie, sound, planning
from sound import sha, check, read_json, write_json
from story import LETTERS, TITLE, NAMES, OBJECTS

BASE=Path(__file__).resolve().parent
FPS=30
SR=44100
WORDS='Аист|Белочка|Волк|Гриб|Домик|Енот|Ёжик|Жираф|Зайчик|Игрушка|Йогурт|Котик|Лиса|Мишка|Носорог|Облако|Петушок|Радуга|Солнышко|Тигр|Улитка|Фонарик|Хомячок|Цыплёнок|Черепаха|Шарик|Щётка|Твёрдый знак|Сыр|Мягкий знак|Эхо|Юла|Яблоко'.split('|')
ALPHABET='АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ'


def check_scene_video(p, frames):
    st=movie.probe(p)['streams']
    check(len(st)==1 and st[0]['codec_type']=='video',f'Ожидалась немая видеосцена: {p.name}')
    v=st[0]
    check((v['codec_name'],v['width'],v['height'],v['pix_fmt'],v['color_space'])==('h264',1920,1080,'yuv420p','bt709'),p.name+': формат')
    check(int(v['nb_frames'])==frames and Fraction(v['avg_frame_rate'])==FPS and abs(float(v['duration'])-frames/FPS)<.001,p.name+': длительность')
    return v


def preflight(root, check_movies=True):
    ed=root/'edit'; plan=read_json(ed/'timeline.json'); cues=read_json(ed/'speech.json'); titles=read_json(root/'art/type/type.json')
    levels=read_json(ed/'audio_check.json');cfg=read_json(root/'voice/fish.json')
    check(plan['timing']=='measured' and (plan['width'],plan['height'],plan['fps'])==(1920,1080,FPS),'Требуется монтаж по WAV в Full HD/30')
    check(LETTERS==ALPHABET and OBJECTS==WORDS and len(NAMES)==33,'Алфавит или примеры изменены')
    lengths,voice,issues=sound.lengths(root)
    check(not issues and not levels['alignmentDifferences'],'Разметка Fish не совпала с текстом: '+str(issues))
    check(len(cues)==len(voice)==len(levels['clips']), 'Не совпадают списки реплик')
    check(set(cues)=={q['clip'] for q in levels['clips']} and levels['minimumSceneVoiceOverBedDb']>10,'Проверка речи и фона')
    check(lengths==read_json(ed/'durations.json'),'Изменились длительности файлов. Пересчитайте звук.')
    expected,lines,_=planning.compile_story(lengths)
    check(lines==cues,'Расхождение с текстом сценария')
    for scene in expected['scenes']:
        if 'letter' in scene:
            k=scene['key']+'_reveal';scene['revealOffset']=min(.5,max(0,voice[k]['words'][0]['start']))
    check(json.loads(json.dumps(expected,ensure_ascii=False))==plan,'Изменился сценарий. Пересчитайте звук и монтаж.')
    total=plan['totalFrames']; fps=plan['fps']; lips=np.loadtxt(ed/'mouth.txt',dtype='f')
    check(len(lips)==total==levels['frameCount'] and np.isfinite(lips).all() and 0<=np.min(lips)<=np.max(lips)<=1,'Огибающая речи')
    with wave.open(str(root/'audio/mix.wav')) as w:
        check((w.getnchannels(),w.getframerate(),w.getsampwidth(),w.getnframes())==(2,SR,2,total*(SR//fps)),'Микс не совпадает с длиной видео')
    rev=movie.revision(root) if check_movies else None
    current=0;selected=[];quiz=[];pauses=[];clip_ids=[];built=[];lights=0
    for i,s in enumerate(plan['scenes']):
        key=s['key'];check(s['start']==current and s['lightsBefore']==lights,key+': разрыв монтажного листа')
        if check_movies:
            p=movie.path_scene(root,i,s)
            check(movie.current(p,rev,s['frames']),f'{p.name}: устаревшая или незавершённая сцена')
            check_scene_video(p,s['frames']);built.append(p.name)
        if 'letter' in s:
            lights+=1;num=str(lights);case=s['letter']+' '+s['letter'].lower()
            check(titles['pair'+num][0]==case==s['pair'] and s['word']==titles['word'+num][0],key+': опечатка в надписях')
            check(s['word'][s['highlight']]==s['letter'] and s['object']==WORDS[lights-1] and s['letter']==ALPHABET[lights-1],key+': соответствие')
            if s['contrast']:check(titles['before'+num][0]==s['contrast'],key+': слово для сравнения')
            marks={b['role']:b for b in s['beats']};r=marks['reveal']
            check(r['speech'].casefold().startswith(s['name']) and s['name'] in marks['together']['speech'].casefold(),key+': название')
            check(abs(s['revealOffset']-voice[r['clip']]['words'][0]['start'])<1/fps,key+': время показа буквы')
            selected.append({'scene':i+1,'pair':case,'object':s['object'],'word':s['word'],'name':s['name'],
                             'captionAt':round(r['start']/fps+s['revealOffset'],4),'repeatSeconds':marks['answer']['frames']/fps})
        check(lights==s['lightsAfter'],key+': гирлянда')
        if 'options' in s:
            quiz.append({'scene':i+1,'answer':s['options'][s['correct']],'position':s['correct']+1})
        for b in s['beats']:
            check(current==b['start'] and b['frames']>0,key+': зазор или наложение')
            n=b['frames'];role=b['role']
            if 'clip' in b:
                k=b['clip'];clip_ids.append(k);meta=voice[k]
                code=hashlib.sha256(json.dumps([b['speech'],cfg],ensure_ascii=False,sort_keys=True).encode()).hexdigest()
                check(meta['fingerprint']==code and meta['words'],k+': настройки Fish Audio или слова')
                check(0<=n*(SR//fps)-meta['samples']<SR//fps,k+': не совпала длина реплики')
                check(meta['peak']<1 and meta['rms']>.004 and lips[current:current+n].max()>.04,k+': уровень или мимика')
            if role in ('guess','choose','answer'):
                check('clip' not in b and 3*fps<=n<=5*fps and np.max(lips[current+2:current+n-2])<.01,key+': пропущена пауза')
                pauses.append(dict(scene=i+1,role=role,seconds=n/fps))
            current+=n
        check(current==s['start']+s['frames'],key+': конец сцены')
    check(total==current and lights==33 and len(selected)==33 and len(clip_ids)==len(set(clip_ids))==len(voice),'Не сходится длина фильма или счётчик букв')
    check(set(clip_ids)==set(voice),'Потеряна реплика')
    return dict(revision=rev,frames=total,duration=total/fps,clipCount=len(voice),speechSeconds=round(sum(lengths.values()),5),
                voiceModel=cfg['model'],locations=len(plan['places']),games=plan['games'],options=quiz,pauses=pauses,
                minSceneVoiceOverBedDb=levels['minimumSceneVoiceOverBedDb'],meanVoiceOverBedDb=levels['meanVoiceOverBedDb'],
                alignmentDifferences=issues,lessons=selected,scenes=built)


def lists(root):
    ed=root/'edit';plan=read_json(ed/'timeline.json');seq=['ffconcat version 1.0'];chapters=[';FFMETADATA1']
    for i,s in enumerate(plan['scenes']):
        key=s['key'];check(re.fullmatch('[a-z0-9_]+',key),'Идентификатор сцены')
        name=movie.path_scene(root,i,s).name
        # The concat demuxer uses integer microseconds. Round absolute boundaries, not each duration,
        # so that rescaling every start to the 90 kHz video time base stays frame-exact.
        boundary=lambda t:(t*1000000+FPS//2)//FPS
        us=boundary(s['start']+s['frames'])-boundary(s['start'])
        seq.extend([f"file '../scenes/{name}'",f'duration {us//1000000}.{us%1000000:06d}'])
        caption=re.sub(r'([\\;#=])',r'\\\1',s['title'].replace('\n',' '))
        chapters += ['[CHAPTER]','TIMEBASE=1/30','START='+str(s['start']),'END='+str(s['start']+s['frames']),'title='+caption]
    return ('\n'.join(seq)+'\n','\n'.join(chapters)+'\n')


def edit_list(root,write=False):
    ed=root/'edit';paths=(ed/'scenes.ffconcat',ed/'chapters.ffmeta')
    for path,txt in zip(paths,lists(root)):
        if write:path.write_text(txt,encoding='utf8')
        else:check(path.read_text(encoding='utf8')==txt,'Пересоздайте монтажный лист: '+path.name)
    return paths


def inspect_movie(path,plan):
    meta=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_chapters','-show_format','-of','json',str(path)]))
    tracks=meta['streams'];video,=[v for v in tracks if v['codec_type']=='video'];audio,=[a for a in tracks if a['codec_type']=='audio']
    total=plan['totalFrames'];d=total/FPS
    check((video['codec_name'],video['width'],video['height'],video['pix_fmt'],video['color_space'])==('h264',1920,1080,'yuv420p','bt709'),'Параметры готового изображения')
    info={k:video.get(k) for k in ('codec_name','nb_frames','r_frame_rate','avg_frame_rate','time_base','start_time','duration')}
    check(Fraction(video['avg_frame_rate'])==FPS and Fraction(video['r_frame_rate'])==FPS and int(video['nb_frames'])==total,f'Число/частота кадров: {info}, файл={path.stat().st_size}, главы={len(meta.get("chapters",[]))}')
    check((audio['codec_name'],audio['sample_rate'],audio['channels'])==('aac',str(SR),2),'Формат звука')
    for stream in (video,audio):check(abs(float(stream['start_time']))<.001 and abs(float(stream['duration'])-d)<1/FPS,'Синхронность потоков')
    check(abs(float(meta['format']['duration'])-d)<1/FPS,'Общая длительность')
    check(len(meta['chapters'])==len(plan['scenes']),'Главы')
    for chap,s in zip(meta['chapters'],plan['scenes']):
        check(chap.get('tags',{}).get('title')==s['title'] and abs(float(chap['start_time'])-s['start']/FPS)<.002, f"Глава: {s['title']} != {chap}")
    check([t['codec_name'] for t in tracks if t['codec_type']=='subtitle']==['mov_text'],'Дорожка субтитров')
    pts=subprocess.check_output(['ffprobe','-v','error','-select_streams','v','-show_entries','packet=pts','-of','csv=p=0',str(path)],text=True)
    stamps=sorted(int(t.split(',')[0]) for t in pts.splitlines() if t.strip())
    step=1/(FPS*Fraction(video['time_base']))
    check(len(stamps)==total and all(ts==i*step for i,ts in enumerate(stamps)),'Скачок времени или неопределённая частота кадров')
    return dict(bytes=path.stat().st_size,sha256=sha(path),chapters=len(meta['chapters']),frames=total,seconds=d,
                video={k:video[k] for k in ('codec_name','width','height','pix_fmt','r_frame_rate','avg_frame_rate','color_space','start_time','duration')},
                audio={k:audio[k] for k in ('codec_name','sample_rate','channels','start_time','duration')},subtitles='mov_text (rus)',continuousPTS=True)


def mux(root,dest):
    seq,chapters=edit_list(root)
    cfg=read_json(BASE/'film.json');plan=read_json(root/'edit/timeline.json')
    # Timecodes are exact multiples of 1/30. Never re-encode the picture a second time.
    temp=dest.with_suffix('.assembling.mp4');temp.parent.mkdir(exist_ok=True,parents=True)
    cmd=['ffmpeg','-nostdin','-hide_banner','-v','error','-xerror','-y','-f','concat','-safe','0','-protocol_whitelist','file','-i',str(seq),
         '-i',str(root/'audio/mix.wav'),'-f','ffmetadata','-i',str(chapters),'-f','srt','-i',str(root/'edit/subtitles.srt'),
         '-map','0:v:0','-map','1:a:0','-map','3:s:0','-map_metadata','2','-map_chapters','2',
         '-c:v','copy','-video_track_timescale','90000','-c:a',cfg['audio'],'-ar',str(SR),'-ac','2','-b:a',cfg['bitrate'],
         '-c:s','mov_text','-disposition:s:0','0','-metadata','title='+TITLE,'-metadata:s:v:0','language=rus',
         '-metadata:s:a:0','language=rus','-metadata:s:s:0','language=rus','-movflags','+faststart',str(temp)]
    try:
        subprocess.run(cmd,check=True)
        info=inspect_movie(temp,plan)
        temp.replace(dest)
    finally:temp.unlink(missing_ok=True)
    return info


def assemble(root):
    report=preflight(root);ed=root/'edit';edit_list(root,True)
    master=mux(root,root/movie.VIDEO)
    write_json(ed/'preflight.json',report);write_json(ed/'media.json',master)
    (root/'release.json').unlink(missing_ok=True)
    return dict(master=master,scenes=len(report['scenes']),letters=len(report['lessons']),clips=report['clipCount'],
                pauses=dict(Counter(b['role'] for b in report['pauses'])),exampleChoices=report['options'])
