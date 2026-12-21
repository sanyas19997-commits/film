"""Export only production assets, then re-open and re-build from a fresh directory."""
import hashlib, json, os, re, sys, tempfile, shutil, subprocess, stat, zipfile
from pathlib import Path, PurePosixPath
from collections import Counter
from PIL import Image
from sound import sha, read_json, write_json, check
from movie import VIDEO, ARCHIVE, path_scene
import finish, nle

BASE=Path(__file__).resolve().parent
CODE=('README.md PROJECT.md Dockerfile config.toml requirements.txt film.json script.py story.py planning.py sound.py '
      'picture.py movie.py titles.py render.cpp portraits.cpp sets.cpp catalog.cpp animals.h bublik.h gem.h journey.h '
      'letters.h magic.h props.h scenery.h woodland.h finish.py nle.py quality.py listen.py rebuild.py release.py').split()
WORKFLOW={
    'Голос Бублика (AI)':'README.md config.toml Dockerfile script.py fish.json',
    'Сценарий и тайминг':'README.md config.toml Dockerfile script.py story.py',
    'Скачать фильм и проект':'README.md config.toml Dockerfile script.py test_download.py api.json'}
FX='bird brook correct hop knock leaves light peep purr rooster sparkle spin step0 step1 step2 swish tit water_drop wind wing wolf'.split()
DATA_EXT={'.jpg','.png','.wav','.mp4','.flac','.ttf'}
GUARDS=[re.compile(s,re.I) for s in (
    r'-----BEGIN [A-Z ]*PRIVATE KEY-----',r'\bBearer\s+[A-Za-z0-9._~+/-]{12,}',
    r'(?:password|passwd|api[_-]?key|session[_-]?id|access[_-]?token|refresh[_-]?token|secret)\b[\'\" ]*[:=]\s*[\'\"][^\'\"\n]{6,}[\'\"]',
    r'(?:^|\n)(?:set-cookie|cookie)\s*:',r'\b[A-Za-z0-9._+%-]+@[A-Za-z0-9.-]+\.[a-z]{2,}\b',
    r'\b(?:sk-[a-z0-9_-]{16,}|eyJ[\w-]{16,}\.[\w-]{10,}\.[\w-]{10,})\b')]


def safe(name):
    p=PurePosixPath(name)
    return (not p.is_absolute() and p.as_posix()==name and '..' not in p.parts and not any(a.startswith('.') for a in p.parts)
           and not any(c in name for c in ('\\',':','\n','\r','\x00')) and name not in ('','.'))


def assert_text(name,data):
    if Path(name).suffix.lower() in DATA_EXT:return
    s=data.decode('utf8')
    for rule in GUARDS:check(not rule.search(s),'Подозрение на чувствительные данные, содержимое скрыто: '+name)
    if name.endswith('.json'):json.loads(s)
    if name.endswith('.py'):compile(s,name,'exec')


def manifest(root):
    files={}
    def add(name,source=None):
        check(safe(name) and name not in files,'Путь или повтор в экспорте')
        f=source if source is not None else root/name
        check(f.is_file() and f.stat().st_size>0 and not f.is_symlink(), 'Нет исходного файла: '+name)
        if Path(name).suffix.lower() not in DATA_EXT:assert_text(name,f.read_bytes())
        if name.endswith(('.jpg','.png')):
            with Image.open(f) as im:im.verify()
            with Image.open(f) as im:check(not im.getexif(),'Лишние метаданные изображения: '+name)
        files[name]=f
    plan=read_json(root/'edit/timeline.json');lines=read_json(root/'edit/speech.json')
    add('README.md',BASE/'PROJECT.md');add(VIDEO);add(nle.TIMELINE)
    for item in CODE:add('src/'+item,BASE/item)
    add('src/workflow/README.md',BASE/'workflow/README.md')
    for step,include in WORKFLOW.items():
        for item in include.split():
            k='workflow/'+step+'/'+item;add('src/'+k,BASE/k)
    for item in ('story.py','planning.py'):
        name=item if item=='story.py' else 'script.py'
        check(sha(BASE/item)==sha(BASE/'workflow'/'Сценарий и тайминг'/name),'Снимок сценария устарел')
    for item in ('fish.py','fish.json'):
        name=item if item=='fish.json' else 'script.py'
        check(sha(root/'voice'/item)==sha(BASE/'workflow'/'Голос Бублика (AI)'/name),'Снимок записи Fish устарел')
        add('voice/'+item)
    cfg=read_json(root/'voice/fish.json')
    check(set(cfg)=={'model','reference_id','language','prosody','format','sample_rate','normalize','latency'} and
          set(cfg['prosody'])=={'speed','volume','normalize_loudness'} and re.fullmatch('[0-9a-f]{32}',cfg['reference_id']),'Настройки голоса вне разрешённого списка')
    for key in lines:
        check(re.fullmatch('[a-z0-9_]+',key),'Идентификатор реплики')
        meta=read_json(root/'voice'/(key+'.json'))
        check(set(meta)=={'fingerprint','peak','rms','samples','seconds','sha256','text','words'} and all(set(w)=={'text','start','end'} for w in meta['words']),'По реплике есть лишние поля')
        for ext in ('wav','json'):add('voice/'+key+'.'+ext)
    for name in ('mix.wav','music.flac','effects.flac',*nle.STEMS):add('audio/'+name)
    for key in FX:add('audio/instruments/'+key+'.wav')
    for i,scene in enumerate(plan['scenes']):
        clip=path_scene(root,i,scene)
        for f in (clip,clip.with_suffix('.json')):add('scenes/'+f.name)
        for suffix in ('','_early'):add('art/frames/'+scene['key']+suffix+'.png')
    for i in range(3):
        for suff in ('','_early'):add('art/frames/selection'+str(i)+suff+'.jpg')
    for i in range(5):add('art/characters/bublik_'+str(i)+'.png')
    for i in range(1,35):add('art/objects/obj'+str(i)+'.png')
    for i in range(1,15):add('art/sets/set'+str(i)+'.png')
    for k in ('sets/leaves.png','sets/world.jpg','objects/objects.jpg','characters/reference.jpg','type/type.json','type/alphabet.jpg'):add('art/'+k)
    for k in read_json(root/'art/type/type.json'):
        check(re.fullmatch('[a-z0-9_]+',k),'Неизвестное имя надписи');add('art/type/'+k+'.png')
    add('fonts/Nunito.ttf');add('fonts/OFL.txt')
    for k in ('timeline.json','speech.json','scenario.md'):add('planning/'+k)
    for k in 'audio_check.json chapters.ffmeta durations.json film.txt media.json mouth.txt preflight.json scenario.md scenes.ffconcat speech.json subtitles.srt timeline.json cue-sheet.tsv'.split():add('edit/'+k)
    for k in ('letters.md','letters.wav','sound.json','picture.json','editor.json','games.jpg','master_first_last.jpg'):add('qc/'+k)
    optional=root/'qc/recognition.json'
    if optional.is_file() and read_json(optional).get('sourceSHA256')==read_json(root/'edit/media.json')['sha256']:add('qc/recognition.json')
    for key in ('lessons','lights','reveal'):
        for i in range(1,4):add('qc/'+key+'_'+str(i)+'.jpg')
    return files


def tests(directory):
    # No network: the companion download tests use two files created in an isolated temporary directory.
    env={**os.environ,'PYTHONDONTWRITEBYTECODE':'1','PYTHONUTF8':'1'}
    result=subprocess.run([sys.executable,'test_download.py'],cwd=directory/'workflow'/'Скачать фильм и проект',env=env,capture_output=True,text=True,timeout=15)
    if result.returncode:raise RuntimeError('Тесты загрузки: '+result.stderr[-1100:])
    return result.stderr.strip().splitlines()[-1]


def quality_ok(root):
    media=read_json(root/'edit/media.json');digest=sha(root/VIDEO);plan=read_json(root/'edit/timeline.json')
    a=read_json(root/'qc/sound.json');v=read_json(root/'qc/picture.json');e=read_json(root/'qc/editor.json');script=read_json(root/'edit/preflight.json')
    check(digest==media['sha256']==v['sha256']==a['sha256'],'Проверки не относятся к текущей версии фильма')
    check(a['clippedSamples']==v['blackOrBlankFrames']==v['freezeCount']==v['abruptChanges']==0,'Не пройден контроль звука или кадров')
    check(media['frames']==v['decodedFrames']==plan['totalFrames']==e['frames'] and v['transitions']==len(plan['scenes'])-1,'Число кадров, сцен или переходов')
    check(len(script['lessons'])==33 and len(script['games'])==6 and script['clipCount']==a['checkedRecordings']==a['subtitleCount'],'Не пройдена проверка реплик')
    check(e['matchPCM'] and e['timeline']==sha(root/nle.TIMELINE) and all(sha(root/'audio'/f)==e['trackHashes'][f] for f in nle.STEMS),'Заменены звуковые дорожки или монтажный проект')
    nle.verify_timeline(root,plan);finish.edit_list(root)
    check(finish.preflight(root)==script,'Обновите монтаж и протокол проверок')
    return media


def pack(root):
    test=tests(BASE);media=quality_ok(root);files=manifest(root);digest={}
    tmp=root/(ARCHIVE+'.partial');target=root/ARCHIVE
    with zipfile.ZipFile(tmp,'w',allowZip64=True,compression=zipfile.ZIP_DEFLATED,compresslevel=3) as z:
        for name,f in files.items():
            info=zipfile.ZipInfo(name,date_time=(2026,1,1,0,0,0));info.create_system=3;info.external_attr=(stat.S_IFREG|0o644)<<16
            info.file_size=f.stat().st_size
            info.compress_type=zipfile.ZIP_STORED if f.suffix in ('.jpg','.png','.flac','.mp4') else zipfile.ZIP_DEFLATED
            h=hashlib.sha256()
            with f.open('rb') as src,z.open(info,'w') as stream:
                while data:=src.read(1048576):h.update(data);stream.write(data)
            digest[name]=h.hexdigest()
        z.writestr('SHA256SUMS',''.join(f'{val}  {key}\n' for key,val in sorted(digest.items())).encode('utf8'))
    check(digest[VIDEO]==media['sha256'],'Изменился оригинал')
    tmp.replace(target);(root/'release.json').unlink(missing_ok=True)
    sizes=Counter(n.split('/')[0] for n in files)
    return {'files':len(files)+1,'zipBytes':target.stat().st_size,'plainBytes':sum(f.stat().st_size for f in files.values()),'groups':dict(sizes),'downloadTests':test,'videoSHA256':media['sha256']}


def run_in(root,*argv,timeout=100):
    proc=subprocess.run([sys.executable,'-B',*argv],cwd=root,capture_output=True,text=True,timeout=timeout,
                        env={'PATH':os.environ['PATH'],'LC_ALL':'C.UTF-8','PYTHONUTF8':'1','OPENBLAS_NUM_THREADS':'1','PYTHONDONTWRITEBYTECODE':'1'})
    if proc.returncode:raise RuntimeError('Проверка распакованного комплекта: '+proc.stderr[-1200:])
    return proc.stdout


def verify_package(root):
    target=root/ARCHIVE;allowed=manifest(root);media=quality_ok(root);nr=len(allowed)+1
    # Keep the temporary tree in private volume storage, not the small in-memory work directory.
    with tempfile.TemporaryDirectory(prefix='roundtrip-',dir=root) as folder:
        base=Path(folder)/'Новая папка';base.mkdir()
        with zipfile.ZipFile(target,'r') as z:
            entries=z.infolist();names=z.namelist()
            check(len(entries)==len(set(names))==nr and set(names)==set(allowed)|{'SHA256SUMS'},'Не весь комплект в архиве')
            check(all(safe(m.filename) and not (m.flag_bits&1) and not stat.S_ISLNK(m.external_attr>>16) for m in entries),'Небезопасный элемент ZIP')
            check(all(z.getinfo(n).file_size==p.stat().st_size for n,p in allowed.items()),'Размер одного из файлов изменился')
            check(z.getinfo('SHA256SUMS').file_size<1048576,'Лишнее в списке сумм')
            check(z.testzip() is None,'CRC-32: повреждён архив')
            z.extractall(base)
        check({p.relative_to(base).as_posix() for p in base.rglob('*') if p.is_file()}==set(names),'Потеря структуры после распаковки')
        manifest_hashes={n:h for h,n in (s.split('  ',1) for s in (base/'SHA256SUMS').read_text('utf8').splitlines())}
        check(set(manifest_hashes)==set(allowed) and all(sha(p)==manifest_hashes[n] for n,p in allowed.items()),'Исходный материал не совпал с упакованным')
        verified=json.loads(run_in(base,'src/rebuild.py','verify'));check(verified['verified']==nr-1,'Не прошла автономная проверка')
        check(sha(base/VIDEO)==media['sha256'],'Видео в архиве отличается от отдельного')
        download=tests(base/'src')
        run_in(base,'src/nle.py','--verify',timeout=60)
        scene=json.loads(run_in(base,'src/rebuild.py','clip','2'))
        remux=json.loads(run_in(base,'src/rebuild.py','mux',timeout=110))
        check(remux['sha256']==media['sha256'] and remux['frames']==media['frames'],'Сборка из ZIP не совпала с оригиналом')
        # Verify that the new copy of the tool sees the existing voices and would charge for no clips.
        inventory=run_in(base,'src/rebuild.py','voices',timeout=30)
        check('"missingOrChanged": []' in inventory and '"recorded": 0' in inventory,'Не найден полный кэш голоса')
        check(sha(base/'rebuilt'/VIDEO)==sha(base/VIDEO),'Повторное сравнение MP4')
        # Smoke test the editable C++ sources independently of the pre-rendered assets.
        frame=run_in(base,'-c',"import sys;sys.path.insert(0,'src');from pathlib import Path;import movie;print(movie.stills(Path('.').resolve(),{'scene':1,'frame':470}))",timeout=45)
        with Image.open(base/'art/frames/view1_470.png') as im:check(im.size==(1920,1080),'Рендер из исходного кода не подтвердился')
    receipt={'status':'verified','files':{s:{'bytes':(root/s).stat().st_size,'sha256':sha(root/s)} for s in (VIDEO,ARCHIVE)},
             'entries':nr,'checksumFiles':verified['verified'],'extractedBytesExcludingManifest':verified['bytes'],'CRC32':'ok','unpacked':True,
             'remuxIdentical':True,'extractedMovieMatches':True,'downloadTests':download,'voiceCacheComplete':True,'newCharges':0,
             'standaloneClip':scene,'compiledRenderer':True,'otioAndPCM':'ok','frames':media['frames'],'seconds':media['seconds']}
    write_json(root/'release.json',receipt)
    return receipt
