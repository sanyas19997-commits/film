"""In-memory route tests. Run as python test_download.py; never make an external request."""
from pathlib import Path
from tempfile import TemporaryDirectory
from io import BytesIO
import hashlib,json,unittest
from urllib.parse import urlsplit, urlencode
from script import serve,links,FILES,ROUTE


class Download(unittest.TestCase):
    def setUp(self):
        self.dir=TemporaryDirectory();self.addCleanup(self.dir.cleanup);self.root=Path(self.dir.name)
        self.keys=list(FILES);self.body={k:bytes([idx])+bytes(range(256))*5001 for idx,k in enumerate(self.keys)}
        self.meta={'status':'verified','files':{}}
        for k,b in self.body.items():
            (self.root/k).write_bytes(b)
            self.meta['files'][k]={'sha256':hashlib.sha256(b).hexdigest(),'bytes':len(b)}
        (self.root/'release.json').write_text(json.dumps(self.meta))

    def call(self,name=None,span=None,method='GET',base='https://space.example.invalid',other=''):
        params='?'+urlencode({'file':name}) if name else ''
        rg='Range: bytes='+span+'\r\n' if span else ''
        req=BytesIO(f'{method} {ROUTE}{params} HTTP/1.1\r\n{rg}{other}\r\n'.encode())
        out=BytesIO();serve(req,out,base,self.root)
        header,body=out.getvalue().split(b'\r\n\r\n',1);lines=header.decode().split('\r\n')
        headers=dict(x.split(': ',1) for x in lines[1:]);code=int(lines[0].split()[1]);return code,headers,body

    def test_links(self):
        for base in ('https://cloud.example.invalid','https://cloud.example.invalid/sample-draft/abc','https://other.example.invalid/dev/mine','/relative/path'):
            code,h,b=self.call(base=base);self.assertEqual(code,200);info=json.loads(b)
            for key,v in info['files'].items():
                self.assertEqual(v['url'],base+ROUTE+'?file='+key);self.assertEqual(urlsplit(v['url']).netloc,urlsplit(base).netloc)

    def test_bytes_and_resume(self):
        for k in self.keys:
            src=self.body[k];code,h,b=self.call(k);self.assertEqual((code,b),(200,src));self.assertEqual(h['Content-Type'],FILES[k]);self.assertEqual(int(h['Content-Length']),len(b));self.assertEqual(h['ETag'],'"'+hashlib.sha256(b).hexdigest()+'"')
            code,h,b=self.call(k,method='HEAD');self.assertEqual((code,b),(200,b''));self.assertEqual(int(h['Content-Length']),len(src))
            for spec,target in [('0-10',src[:11]),('-54',src[-54:]),('1200451-',src[1200451:]),('7-9000000',src[7:])]:
                code,h,b=self.call(k,span=spec);self.assertEqual(code,206);self.assertEqual(b,target);self.assertEqual(int(h['Content-Length']),len(target))
            code,h,b=self.call(k,'3-12',other='If-Range: "old-version"\r\n');self.assertEqual((code,b),(200,src))
            for spec in ('-0','-','8-3','2000000-','0-3,9-23'):
                self.assertEqual(self.call(k,span=spec)[0],416)

    def test_blocks_unreleased(self):
        self.assertEqual(self.call('voice/fish.json')[0],404);self.assertEqual(self.call('../release.json')[0],404)
        self.assertEqual(self.call(self.keys[0],method='POST')[0],405)
        (self.root/self.keys[0]).write_bytes(b'partial')
        self.assertEqual(self.call(self.keys[1])[0],404);self.assertEqual(json.loads(self.call()[2])['status'],'pending')
        (self.root/'release.json').unlink();self.assertEqual(self.call(self.keys[0])[0],404)


if __name__=='__main__':unittest.main()
