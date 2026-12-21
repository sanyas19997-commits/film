"""Serve only the two files in a committed, verified release. No user-supplied paths."""
import json
import os
from pathlib import Path
import re
import sys
from urllib.parse import parse_qs, urlencode, urlsplit

FILES = {'volshebny_alphabet_forest.mp4': 'video/mp4', 'volshebny_les_alphabet_project.zip': 'application/zip'}
ROOT = Path('/storage/alfales-dqlalk')
ROUTE = '/bublik-forest/download'


def links(base):
    address = base.rstrip('/') + ROUTE
    return {k:address+'?'+urlencode({'file': k}) for k in FILES}


def byte_range(value, size):
    m = re.fullmatch(r'bytes=(\d{0,20})-(\d{0,20})', value.strip(), flags=re.I)
    if not m or not any(m.groups()):raise ValueError('range')
    left, right = m.groups()
    first = int(left) if left else max(0, size-int(right))
    last = min(int(right),size-1) if left and right else size-1
    if first>last or first>=size:raise ValueError('range')
    return first, last


def serve(src, dst, base, directory=ROOT):
    request = src.readline(8192).decode('latin-1').split()
    method = request[0] if request else ''
    def headers(code, mime, n, extra=None):
        h = {'Content-Type':mime,'Content-Length':str(n), 'Cache-Control':'private, no-store, no-transform',
             'X-Content-Type-Options':'nosniff', 'Referrer-Policy':'no-referrer'}
        h.update(extra or {})
        lines = [f'HTTP/1.1 {code}']+[f'{k}: {v}' for k,v in h.items()]
        dst.write(('\r\n'.join(lines)+'\r\n\r\n').encode('ascii'))
    def answer(code, data, extra=None):
        buf=(json.dumps(data,ensure_ascii=False)+'\n').encode('utf8')
        headers(code,'application/json; charset=utf-8',len(buf),extra)
        if method!='HEAD':dst.write(buf)
    if len(request)!=3:return answer('400 Bad Request',{'error':'Неверный запрос'})
    if method not in ('GET','HEAD'):return answer('405 Method Not Allowed',{'error':'Только чтение'},{'Allow':'GET, HEAD'})
    h={}
    for _ in range(200):
        row=src.readline(32768)
        if not row.strip():break
        name,_,v=row.decode('latin-1').partition(':');h[name.lower().strip()]=v.strip()
    try:params=parse_qs(urlsplit(request[1]).query, keep_blank_values=True, max_num_fields=5)
    except ValueError:return answer('400 Bad Request',{'error':'Некорректные параметры'})
    addresses=links(base)
    meta=directory/'release.json'
    report=json.loads(meta.read_text('utf8')) if meta.is_file() else {}
    valid={}
    if report.get('status')=='verified':
        for k in FILES:
            info=report.get('files',{}).get(k,{})
            f=directory/k
            if (f.is_file() and not f.is_symlink() and f.stat().st_size==info.get('bytes')
                    and re.fullmatch('[a-f0-9]{64}',info.get('sha256',''))):
                valid[k]={'url':addresses[k],'bytes':info['bytes'],'sha256':info['sha256']}
    if len(valid)!=2:valid={}
    if not params:return answer('200 OK',{'status':'verified' if valid else 'pending','files':valid})
    if set(params)!={'file'} or len(params['file'])!=1:return answer('400 Bad Request',{'error':'Укажите одно имя файла'})
    name=params['file'][0]
    if name not in valid:return answer('404 Not Found',{'error':'Запрошенный файл недоступен'})
    info=valid[name];size=info['bytes'];first,last=0,size-1
    etag='"'+info['sha256']+'"'
    extra={'Content-Disposition':f'attachment; filename="{name}"','Accept-Ranges':'bytes','ETag':etag}
    code='200 OK'
    if method=='GET' and 'range' in h and h.get('if-range',etag)==etag:
        try:first,last=byte_range(h['range'],size)
        except ValueError:return answer('416 Range Not Satisfiable',{'error':'Неверный диапазон'},{'Content-Range':f'bytes */{size}'})
        code='206 Partial Content';extra['Content-Range']=f'bytes {first}-{last}/{size}'
    left=last-first+1
    headers(code, FILES[name], left, extra)
    if method=='HEAD':return
    with (directory/name).open('rb',buffering=1024*1024) as f:
        f.seek(first)
        while left:
            block=f.read(min(left,1024*1024))
            if not block:raise IOError('Чтение файла прервано')
            dst.write(block);left-=len(block)


if __name__=='__main__':
    serve(sys.stdin.buffer,sys.stdout.buffer,os.environ['_3B_WORKFLOW_BASE_URL'])
