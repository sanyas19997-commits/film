"""Make a short listening reel without extra synthesis. Optional local recognition is not a human review."""
from pathlib import Path
import json, wave, math, argparse
import numpy as np
from sound import check,read_json,sha,write_json,SR as HALF_RATE,RATE
from planning import tc


def samples(root,k):
    f=root/'voice'/(k+'.wav');meta=read_json(f.with_suffix('.json'))
    check(sha(f)==meta['sha256'],k+': SHA-256')
    with wave.open(str(f),'rb') as w:
        check((w.getnchannels(),w.getframerate(),w.getsampwidth())==(1,RATE,2),'Формат WAV')
        data=np.frombuffer(w.readframes(w.getnframes()),'<i2')
    return data,meta['words']


def lead(data,words,name):
    count=len(name.split());initial=words[:count]
    check(' '.join(q['text'].lower() for q in initial)==name,'Не найдена метка первого слова: '+name)
    end=initial[-1]['end'];next_word=words[count]['start'] if len(words)>count else len(data)/RATE
    last=round(min(end+.12,(end+next_word)/2)*RATE)
    return data[:last]


def review(root,folder=None):
    plan=read_json(root/'edit/timeline.json');out=folder or (root/'qc');out.mkdir(exist_ok=True,parents=True)
    listing=['**Проверка произношения**','',
        'В `letters.wav` собраны фрагменты записей Fish Audio: сначала название при знакомстве, затем полная реплика совместного повтора. Нет музыки и эффектов. Это запись для проверки взрослым, а не сокращённый урок. В фильме перед повтором есть отдельное время для ребёнка.','',
        'Время указано как ЧЧ:ММ:СС:КК, 30 кадров/с. В первой колонке — позиция в звуковой подборке. Остальные позиции относятся к полному фильму.','',
        '| Подборка | Буквы | Пример | Первое название в фильме | Повтор в фильме |',
        '|---|---|---|---|---|']
    count=0;duration=0;file=out/'letters.wav'
    with wave.open(str(file),'wb') as w:
        w.setparams((1,2,RATE,0,'NONE','not compressed'))
        for s in plan['scenes']:
            if 'letter' not in s:continue
            marks={b['role']:b for b in s['beats']};a=marks['reveal'];b=marks['together']
            count+=1;listing.append(f"| {tc(round(duration*30/RATE))} | {s['pair']} | {s['word']} | {tc(a['start']+round(s['revealOffset']*30))} | {tc(b['start'])} |")
            for clip,gap in ((a,.32),(b,.65)):
                data,words=samples(root,clip['clip'])
                if clip is a:data=lead(data,words,s['name'])
                y=data.astype('f');y[:180]*=np.linspace(0,1,180);y[-380:]*=np.linspace(1,0,380)
                check(np.std(y)>90,clip['clip']+': нет звука')
                pause=round(gap*RATE);w.writeframes(y.round().astype('<i2').tobytes());w.writeframes(bytes(2*pause))
                duration+=len(data)+pause
    check(count==33,'Неполная подборка')
    listing+=['','Обратите внимание на «е» и «ё», название «и краткое», «эм», отдельную гласную «ы» и слова «сел — съел», «угол — уголь». Разметка синтезатора и распознавание речи не заменяют прослушивание человеком. Нулевая длительность отдельного служебного слова в автоматических метках не означает вырезанную реплику: звук монтируется по длине WAV.']
    (out/'letters.md').write_text('\n'.join(listing)+'\n','utf8')
    return {'letters':count,'seconds':round(duration/RATE,3),'sha256':sha(file)}


def asr(root,model_path,folder=None):
    # Optional diagnostic: all 33 names compete on every clip. Never condition it on just the desired letter.
    from vosk import Model, SetLogLevel, KaldiRecognizer
    SetLogLevel(-1);model=Model(str(model_path))
    out=folder or (root/'qc');out.mkdir(exist_ok=True,parents=True)
    scenes=[s for s in read_json(root/'edit/timeline.json')['scenes'] if s.get('letter')]
    names=[s['name'] for s in scenes]+['йо','и краткая','чё','[unk]'];results=[]
    for s in scenes:
        row=dict(letter=s['letter'],expected=s['name'])
        for role in ('reveal','together'):
            data,words=samples(root,s['key']+'_'+role);parts=s['name'].split();n=len(parts)
            j=next(j for j in range(len(words)-n+1) if [a['text'].casefold() for a in words[j:j+n]]==parts)
            left=max(0,words[j]['start']-.08);right=words[j+n-1]['end']+.1
            x=data[round(left*RATE):round(right*RATE)]
            x=np.interp(np.arange(0,len(x),RATE/16000),np.arange(len(x)),x).astype('<i2')
            rec=KaldiRecognizer(model,16000,json.dumps(names,ensure_ascii=False));rec.SetMaxAlternatives(4)
            rec.AcceptWaveform(bytes(9000)+x.tobytes()+bytes(11000))
            row[role]=[alt.get('text','') for alt in json.loads(rec.FinalResult()).get('alternatives',[])]
        results.append(row)
    report={'model':Path(model_path).name,'scope':'Отдельные названия, словарь из всего алфавита и вариантов чтения. Возможны совпадения по звучанию и пропуски. Не оценка диктора и не доказательство идеального произношения.', 'clips':results}
    write_json(out/'recognition.json',report)
    return {'letters':len(results),'checkByEar':[r for r in results if any((r[t] or [''])[0]!=r['expected'] for t in ('reveal','together'))]}


if __name__=='__main__':
    ap=argparse.ArgumentParser(description='Собрать контрольную фонограмму названий и повторов')
    ap.add_argument('--model',type=Path,help='Локальный каталог модели Vosk для необязательной проверки')
    args=ap.parse_args();root=Path(__file__).resolve().parents[1];out=root/'rebuilt/review'
    print(review(root,out))
    if args.model:print(asr(root,args.model,out))
