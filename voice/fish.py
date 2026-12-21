"""Синтез реплик Fish Audio. В 3B авторизация добавляется коннектором."""
import base64
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from urllib import request, error
from email.utils import parsedate_to_datetime
from array import array
import math, json, random, time, hashlib, wave, sys, os, io, fcntl

HERE = Path(__file__).resolve().parent
DATA = Path('/storage/alfales-dqlalk')
CONFIG = json.loads((HERE/'fish.json').read_text(encoding='utf8'))
DEADLINE = time.monotonic()+275
ENDPOINT = 'https://api.fish.audio/v1/tts/stream/with-timestamp'


def stats(pcm, rate):
    if len(pcm)%2 or not int(rate*.33)*2 <= len(pcm) <= rate*2*45:
        raise ValueError('length_out_of_range')
    sig = array('h',pcm)
    if sys.byteorder == 'big': sig.byteswap()
    pk = max(-min(sig),max(sig))/32768
    rms = math.sqrt(sum(x*x for x in sig)/len(sig))/32768
    if pk<.01 or rms<.001: raise ValueError('silent')
    return dict(seconds=round(len(sig)/rate,5), peak=round(pk,5), rms=round(rms,5), samples=len(sig))


def parse(stream, rate, deadline):
    data, segments = bytearray(), {}
    for line in stream:
        if time.monotonic() >= deadline: raise TimeoutError('time_budget')
        if not line.startswith(b'data:'): continue
        message=line[5:].strip()
        if not message or message==b'[DONE]': continue
        item=json.loads(message)
        if item.get('error'): raise ValueError('fish_event_error')
        if item.get('audio_base64'): data.extend(base64.b64decode(item['audio_base64'],validate=True))
        if item.get('alignment'):
            off=item.get('chunk_audio_offset_sec',0)
            segments[item.get('chunk_seq',0)]=[dict(text=m['text'],start=round(off+m['start'],4),end=round(off+m['end'],4)) for m in item['alignment']['segments']]
    words=[m for k in sorted(segments) for m in segments[k]]
    info=stats(data,rate)
    if words and words[-1]['end'] > info['seconds']*1.17+.12: raise ValueError('truncated')
    buf=io.BytesIO()
    with wave.open(buf,'wb') as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(rate); f.writeframes(data)
    return buf.getvalue(), dict(**info,words=words)


def retry_after(header):
    if not header: return 0
    try: return max(0,float(header))
    except ValueError:
        try: return max(0,parsedate_to_datetime(header).timestamp()-time.time())
        except (TypeError,ValueError):return 0


def synth(text, config, deadline, extra=None):
    body=dict(config,text=text)
    headers={'Content-Type':'application/json','Accept':'text/event-stream','model':body.pop('model')}
    if extra: headers.update(extra)
    req=request.Request(ENDPOINT, data=json.dumps(body, ensure_ascii=False).encode(), headers=headers)
    # Повторяем только запрос, отклонённый до генерации (429). После неясного сбоя
    # не дублируем потенциально платный синтез без явной следующей команды.
    for attempt in range(4):
        if deadline-time.monotonic() < 38: raise TimeoutError('time_budget')
        try:
            with request.urlopen(req,timeout=32) as stream:
                return parse(stream,body['sample_rate'],deadline)
        except error.HTTPError as e:
            label='fish_http_'+str(e.code)+'_'+str(e.headers.get('x-fish-error-code',''))[:64]
            if e.code!=429 or attempt>=3: raise RuntimeError(label) from None
            wait=max(retry_after(e.headers.get('Retry-After')), (2**attempt)+random.uniform(.2,.95))
            if deadline-time.monotonic()<wait+38: raise TimeoutError('retry_after_beyond_budget')
            time.sleep(wait)


def digest(text, cfg):
    return hashlib.sha256(json.dumps([text,cfg],ensure_ascii=False,sort_keys=True).encode()).hexdigest()


def production():
    commands=json.loads(sys.stdin.read().strip() or '{}')
    speech=json.loads((DATA/'planning/speech.json').read_text())
    path=DATA/'voice';path.mkdir(parents=True,exist_ok=True)
    action=commands.get('action','inventory')
    if action not in ['record','inventory']: raise ValueError('unknown action')
    keys=list(speech)
    if 'clips' in commands:
        keys=list(dict.fromkeys(commands['clips']))
        if not set(keys)<=set(speech): raise ValueError('unknown clip')
    def valid(k):
        meta=path/(k+'.json'); audio=path/(k+'.wav')
        if not (meta.exists() and audio.exists()): return False
        m=json.loads(meta.read_text())
        return m['fingerprint']==digest(speech[k],CONFIG) and m['sha256']==hashlib.sha256(audio.read_bytes()).hexdigest()
    def unit(k):
        if time.monotonic()>DEADLINE-41: return k, 'queued'
        meta=path/(k+'.json'); audio=path/(k+'.wav')
        with open(meta,'a+b') as h:
            fcntl.flock(h,fcntl.LOCK_EX)
            if meta.stat().st_size and valid(k): return k,'saved'
            try:
                wav,m=synth(speech[k],CONFIG,DEADLINE)
            except Exception as e:
                if not h.tell() and not meta.stat().st_size:
                    h.write(b'{"fingerprint":"failed"}'); h.flush()
                return k, (str(e)[:80] if type(e) in (ValueError,TimeoutError,RuntimeError) else type(e).__name__)
            m.update(fingerprint=digest(speech[k],CONFIG),sha256=hashlib.sha256(wav).hexdigest(),text=speech[k])
            with open(audio,'a+b') as af:
                fcntl.flock(af,fcntl.LOCK_EX);af.truncate(0);af.write(wav);af.flush()
            h.truncate(0);h.write(json.dumps(m,ensure_ascii=False).encode());h.flush()
            return k, 'saved'
    tasks=[k for k in keys if not valid(k)]
    result={}
    if action=='record' and tasks:
        budget=int(commands.get('limit',30))
        if not 1<=budget<=150:raise ValueError('invalid limit')
        with ThreadPoolExecutor(max_workers=3) as pool:
            for i in range(0,min(len(tasks),budget),3):
                batch=dict(pool.map(unit,tasks[i:min(i+3,budget)]));result.update(batch)
                if any(v!='saved' for v in batch.values()):break
    if action=='record':
        for src in ('fish.json','script.py'):
            target=path/('fish.json' if src=='fish.json' else 'fish.py')
            if not target.exists() or target.read_bytes()!=(HERE/src).read_bytes():target.write_bytes((HERE/src).read_bytes())
    records={k:json.loads((path/(k+'.json')).read_text()) for k in speech if valid(k)}
    pending=[k for k in speech if k not in records]
    print(json.dumps(dict(state='ready' if not pending else 'pending',saved=len(records),remaining=len(pending),
        next_clips=pending[:3],seconds=round(sum(m['seconds'] for m in records.values()),2),
        new_clips=sum(v=='saved' for v in result.values()),error={k:v for k,v in result.items() if v!='saved'},
        clips_without_timestamps=[k for k,m in records.items() if not m['words']],
        sample=[(k,records[k]['seconds'],len(records[k]['words'])) for k in result if k in records][:4]),ensure_ascii=False))


if __name__=='__main__':production()
