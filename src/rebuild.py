"""Command-line companion for an extracted project. No network unless `voices --record` is specified."""
import argparse, hashlib, json, math, os, re, shutil, subprocess, sys, time, wave
from pathlib import Path

SRC=Path(__file__).resolve().parent
ROOT=SRC.parent
OUT=ROOT/'rebuilt'
WORK=ROOT/'work'
NAME='volshebny_alphabet_forest.mp4'


def verify(root=ROOT):
    # Only the shipped files are part of the original snapshot. Outputs below rebuilt/ and work/ are independent.
    table=root/'SHA256SUMS';seen=set();size=0
    for entry in table.read_text('utf8').splitlines():
        digest,name=entry.split('  ',1);file=root/name
        if name in seen or not name or not re.fullmatch('[a-f0-9]{64}',digest) or file.is_symlink() or not file.resolve().is_relative_to(root.resolve()):
            raise ValueError('Небезопасный элемент списка: '+name)
        with file.open('rb') as f:
            if hashlib.file_digest(f,'sha256').hexdigest()!=digest:raise ValueError('Не совпала сумма: '+name)
        seen.add(name);size+=file.stat().st_size
    if not {NAME,'README.md','src/rebuild.py','edit/timeline.json','audio/mix.wav','voice/fish.json'}<=seen:raise ValueError('Неполный манифест')
    return dict(verified=len(seen),bytes=size)


def workspace():
    WORK.mkdir(exist_ok=True)
    for part in ('fonts','voice'):
        dest=WORK/part
        if not dest.exists():shutil.copytree(ROOT/part,dest,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
    return WORK


def voices(do_record=False,only=None):
    # This command is for a computer outside 3B. In 3B, use the separate Fish Audio connector step.
    import planning
    root=workspace();planning.save(root/'planning')
    folder=root/'voice';sys.path.insert(0,str(folder));import fish
    cfg=json.loads((folder/'fish.json').read_text('utf8'))
    if cfg.get('format')!='pcm' or cfg.get('sample_rate')!=44100:raise ValueError('Нужен PCM 44100 Гц')
    speech=json.loads((root/'planning/speech.json').read_text('utf8'));keys=list(speech) if not only else list(dict.fromkeys(only))
    if set(keys)-set(speech):raise ValueError('Проверьте имена реплик по work/planning/speech.json')
    queue=[]
    for k in keys:
        if not re.fullmatch('[a-z0-9_]+',k):raise ValueError('Неподдерживаемое имя')
        audio=folder/(k+'.wav');meta=folder/(k+'.json')
        if audio.is_file() and meta.is_file():
            m=json.loads(meta.read_text('utf8'))
            if m.get('fingerprint')==fish.digest(speech[k],cfg) and m.get('sha256')==hashlib.sha256(audio.read_bytes()).hexdigest():continue
        queue.append(k)
    if not do_record or not queue:return {'missingOrChanged':queue,'characters':sum(len(speech[k]) for k in queue),'recorded':0}
    if os.environ.get('_3B_WORKFLOW_BASE_URL'):raise RuntimeError('Внутри 3B используйте подключённый шаг озвучки')
    credential=os.environ.get('FISH_AUDIO_API_KEY','').strip()
    if not credential:raise RuntimeError('Не задана переменная окружения FISH_AUDIO_API_KEY')
    for k in queue:
        text=speech[k]
        try:
            data,meta=fish.synth(text,cfg,time.monotonic()+125,{'Authorization':'Bearer '+credential})
        except Exception as e:
            raise RuntimeError(f'{k}: не удалось получить запись ({type(e).__name__}); проверьте подключение, квоту и стоимость до повтора') from None
        if not meta.get('words'):raise ValueError('Нет меток слов: '+k)
        meta.update(fingerprint=fish.digest(text,cfg),sha256=hashlib.sha256(data).hexdigest(),text=text)
        for ext,buf in [('wav',data),('json',json.dumps(meta,ensure_ascii=False).encode('utf8'))]:
            path=folder/(k+'.'+ext);tmp=path.with_suffix('.'+ext+'.tmp')
            tmp.write_bytes(buf);tmp.replace(path)
        print('Записано:',k)
    return {'recorded':len(queue)}


def clip(index):
    import movie
    from sound import read_json,sha,check
    plan=read_json(ROOT/'edit/timeline.json');rows=plan['scenes']
    if not (1<=index<=len(rows)):raise ValueError('Номер сцены начинается с 1')
    s=rows[index-1];v=movie.path_scene(ROOT,index-1,s)
    check(sha(v)==read_json(v.with_suffix('.json'))['sha256'],'Не совпадает контрольная сумма видео')
    dest=OUT/'clips'/v.name;dest.parent.mkdir(parents=True,exist_ok=True)
    with wave.open(str(ROOT/'audio/mix.wav'),'rb') as w:
        w.setpos(s['start']*1470);audio=w.readframes(s['frames']*1470)
    subprocess.run(['ffmpeg','-hide_banner','-v','error','-y','-i',str(v),'-f','s16le','-ar','44100','-ac','2','-i','pipe:0',
                    '-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac','-b:a','192k','-movflags','+faststart',str(dest)],input=audio,check=True)
    vp,ap=movie.probe(dest)['streams'][:2]
    check(int(vp['nb_frames'])==s['frames'] and abs(float(ap['duration'])-s['frames']/30)<1/30,'Синхронность клипа')
    return {'clip':dest.name,'seconds':s['frames']/30}


def main():
    p=argparse.ArgumentParser(description='Алфавит Бублика. Пересборка из локального проекта')
    commands=p.add_subparsers(dest='cmd',required=True)
    commands.add_parser('verify',help='Проверить поставку по SHA-256, без внешних библиотек')
    commands.add_parser('mux',help='Пересобрать из 42 готовых сцен и полного звука')
    c=commands.add_parser('clip',help='Выгрузить одну сцену со звуком');c.add_argument('number',type=int)
    c=commands.add_parser('check',help='Декодировать и сверить оригинал или собранную копию');c.add_argument('--rebuilt',action='store_true')
    commands.add_parser('plan',help='Собрать новый сценарий в work/')
    c=commands.add_parser('voices',help='Показать изменённые реплики; запись только с --record')
    c.add_argument('--record',action='store_true',help='Запросить платный синтез отсутствующих или изменённых реплик');c.add_argument('clips',nargs='*')
    commands.add_parser('prepare',help='Регенерировать звук, декорации, надписи и мизансцены в work/')
    c=commands.add_parser('render',help='Рендерить новую версию в work/scenes/ по номерам, по умолчанию все')
    c.add_argument('scenes',type=int,nargs='*');c.add_argument('--redo',action='store_true')
    commands.add_parser('finish',help='Свести новую версию из work/ и проверить обе дорожки')
    args=p.parse_args()
    if args.cmd=='verify':return verify()
    if args.cmd=='plan':
        import planning
        planning.save(workspace()/'planning');return {'local':'work/planning'}
    if args.cmd=='voices':return voices(args.record,args.clips)
    if args.cmd=='clip':return clip(args.number)
    import movie,finish,quality,sound,listen
    if args.cmd=='mux':
        finish.preflight(ROOT);return finish.mux(ROOT,OUT/NAME)
    if args.cmd=='check':
        source=(OUT if args.rebuilt else ROOT)/NAME;qc=OUT/('qc-rebuilt' if args.rebuilt else 'qc-original')
        info=finish.inspect_movie(source,sound.read_json(ROOT/'edit/timeline.json'))
        return {'info':info,'audio':quality.compare_audio(ROOT,source,qc),'picture':quality.motion(ROOT,source,qc)}
    root=workspace()
    if args.cmd=='prepare':
        import picture,titles
        missing=voices()['missingOrChanged']
        if missing:raise ValueError('Нет соответствующих реплик: '+', '.join(missing))
        for op in (sound.run,titles.run,picture.portraits,picture.sets,picture.catalog,listen.review):print(op(root))
        return movie.stills(root,{})
    if args.cmd=='render':
        params={'budget':float('inf'),'redo':args.redo}
        if args.scenes:params['indices']=list(dict.fromkeys(i-1 for i in args.scenes))
        return movie.encode(root,params)
    if args.cmd=='finish':
        return {'master':finish.assemble(root),'audio':quality.compare_audio(root),'video':quality.motion(root)}
    raise ValueError(args.cmd)


if __name__=='__main__':
    print(json.dumps(main(),ensure_ascii=False,indent=2))
