"""Студия Бублика. Команды в stdin или в локальном интерфейсе сборки."""
from pathlib import Path
import json, sys, os
import sound

ROOT = Path('/storage/alfales-dqlalk')


def inventory(root):
    result={}
    for d in sorted(root.iterdir()):
        if d.is_dir():
            files=[p for p in d.rglob('*') if p.is_file()]
            result[d.name]={'files':len(files),'bytes':sum(p.stat().st_size for p in files)}
    return result


def produce(root, opt):
    action=opt.get('action','inventory')
    if action=='inventory':return inventory(root)
    if action=='audio':return sound.run(root)
    if action in ('stills','encode'):
        import movie
        return (movie.stills if action=='stills' else movie.encode)(root,opt)
    if action in ('pack','verify_package'):
        import release
        return (release.pack if action=='pack' else release.verify_package)(root)
    if action=='editor':
        import nle
        return nle.run(root)
    if action=='listening':
        import listen
        return listen.review(root)
    if action in ('qc_video','qc_audio'):
        import quality
        return (quality.motion if action=='qc_video' else quality.compare_audio)(root)
    if action=='assemble':
        import finish
        return finish.assemble(root)
    if action=='type':
        import titles
        return titles.run(root)
    if action=='catalog':
        import picture
        return picture.catalog(root)
    if action=='sets':
        import picture
        return picture.sets(root)
    if action=='portraits':
        import picture
        return picture.portraits(root)
    raise ValueError('Неизвестное действие: '+action)


if __name__=='__main__':
    args=json.loads(sys.stdin.read().strip() or '{}')
    print(json.dumps(produce(ROOT,args),ensure_ascii=False))
