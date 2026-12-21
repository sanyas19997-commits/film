"""Подготовка монтажного листа: python script.py [папка] [хронометраж.json]."""
from copy import deepcopy
from pathlib import Path
import json
import math
import re
import sys

from story import LETTERS, OBJECTS, PLACES, SCENES, TITLE

FPS = 30
ROOT = Path('/storage/alfales-dqlalk')
GAMES = {'guess': 'Кого мы встретили?', 'find': 'Найди букву', 'repeat': 'Повторяй за мной',
         'home': 'Кто здесь живёт?', 'word': 'Что начинается на эту букву?',
         'recall': 'Вспоминаем изученные буквы'}
CUES = {'answer': 'Повторение ребёнком', 'guess': 'Самостоятельный ответ',
        'choose': 'Поиск ответа без подсказки', 'spark': 'Вспыхивает следующий огонёк',
        'approach': 'Подход к находке', 'confirm': 'Закрепление ответа', 'title': 'Название фильма',
        'rise': 'Взлёт', 'pan': 'Панорама', 'settle': 'Посадка', 'walk': 'Выход на тропинку',
        'light': 'Свет гирлянды', 'goodbye': 'Прощание', 'breath': 'Пауза между фразами'}


def check(test, message):
    if not test:
        raise ValueError(message)


def validate(scenes):
    lessons = [s for s in scenes if 'letter' in s]
    golden = 'АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ'
    check(''.join(s['letter'] for s in lessons) == golden == LETTERS, 'Нарушен порядок алфавита')
    check([s['object'] for s in lessons] == OBJECTS, 'Неверная последовательность объектов')
    check(len(set(s['key'] for s in scenes)) == len(scenes), 'Повтор номера сцены')
    check(list(dict.fromkeys(s['place'] for s in scenes)) == list(range(1,11)), 'Маршрут неполный')
    check(set(g for s in scenes for g in s.get('games', [])) == set(GAMES), 'Неполный набор игр')
    for s in scenes:
        key = s['key']
        roles = [b['role'] for b in s['beats']]
        check(len(set(roles)) == len(roles), key + ': неуникальный номер реплики')
        for b in s['beats']:
            check(('speech' in b) != ('seconds' in b), key + ': пауза не может быть репликой')
            if b['role'] in ('answer','guess','choose'):
                check(3 <= b['seconds'] <= 5, key + ': слишком короткая или длинная пауза')
        if 'letter' in s:
            l = s['letter']
            check(s['pair'] == l+' '+l.lower(), key + ': пара букв')
            check(s['word'][s['highlight']] == l, key + ': место подсветки')
            ck = {'Ъ': ('СЪЕЛ', 1), 'Ы': ('СЫР', 1), 'Ь': ('УГОЛЬ', 4)}
            check((s['word'], s['highlight']) == ck.get(l, (s['object'].upper(), 0)), key + ': неверный пример')
            check(roles[-5:] == ['discovery','reveal','answer','together','spark'], key + ': ход урока')
            for name in ['reveal','together']:
                check(s['name'] in s['beats'][roles.index(name)]['speech'].lower(), key + ': нет названия буквы')
        if 'options' in s:
            check(roles == ['challenge','choose','solution','confirm'], key + ': ход игры')
            check(len(set(s['options'])) == 3, key + ': нужно три варианта')
            check([i for i,w in enumerate(s['options']) if w.startswith(s['target'])] == [s['correct']], key + ': неверный ответ')
        if 'ask' in roles:
            check(roles[roles.index('ask')+1] == 'guess', key + ': пропущено время для ответа')


def estimate(text):
    # Цифры используются исключительно в предварительном монтажном листе.
    syllables = len(re.findall('[аеёиоуыэюя]', text.lower()))
    return max(1.4, syllables/4.3 + .19*len(re.findall('[?!.,:—]', text)) + .15)


def tc(frame):
    sec, f = divmod(frame, FPS)
    return f'{sec//3600:02}:{sec//60%60:02}:{sec%60:02}:{f:02}'


def compile_story(durations=None):
    scenes = deepcopy(SCENES)
    validate(scenes)
    current = lights = 0
    lines, voice = [], {}
    for s in scenes:
        key = s['key']
        s.update(start=current, lightsBefore=lights)
        name, desc = PLACES[s['place']]
        lines.extend(['', f"#### {tc(current)} · {s['title']}", '', f'**{name}**. {desc}', '', s['direction'], ''])
        if 'pair' in s:
            lines.extend([f"На появлении буквы: **{s['pair']}** · **{s['word']}**. Выделить букву № {s['highlight']+1}.", ''])
        if 'options' in s:
            lines.extend(['Варианты: ' + ' · '.join(s['options']) + '. Ответ после паузы: **' + s['options'][s['correct']] + '**.', ''])
        cuts = []
        for b in s['beats']:
            role = b['role']
            text = b.get('speech')
            if text:
                clip = f'{key}_{role}'
                voice[clip] = text
                b['clip'] = clip
                if durations is not None:
                    check(clip in durations, 'Нет аудиохронометража: '+clip)
                    seconds = durations[clip]
                    check(isinstance(seconds, (float,int)) and math.isfinite(seconds) and seconds>0, 'Неверная длительность: '+clip)
                else:
                    seconds = estimate(text)
                if cuts and 'speech' in cuts[-1]:
                    cuts.append(dict(role='breath', start=current, frames=10))
                    current += 10
                label = f'Бублик: «{text}»'
            else:
                seconds = b['seconds']
                label = f"{CUES[role]} · {seconds:g} с, без реплики"
            frames = math.ceil(seconds*FPS-1e-8)
            lines.append(f'- `{tc(current)}` {label}')
            b.update(start=current, frames=frames)
            cuts.append(b)
            current += frames
        lights += int('letter' in s)
        s.update(beats=cuts, frames=current-s['start'], lightsAfter=lights)
    check(durations is None or set(durations) == set(voice), 'Лишние данные в списке реплик')
    return dict(title=TITLE, fps=FPS, timing='estimate' if durations is None else 'measured',
                width=1920, height=1080, totalFrames=current, places=PLACES, games=GAMES, scenes=scenes), voice, lines


def save(folder, durations=None):
    data, voice, lines = compile_story(durations)
    preview = durations is None
    folder.mkdir(parents=True, exist_ok=True)
    for name, content in [('timeline.json', data), ('speech.json', voice)]:
        (folder/name).write_text(json.dumps(content, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    note = 'Предварительно: длительности реплик оценены по тексту, а не по записи.' if preview else 'Длины реплик определены по аудиозаписям.'
    header = [f"**{TITLE}**", '', note, f"Монтаж: 30 кадров/с, ЧЧ:ММ:СС:КК. Итого: {tc(data['totalFrames'])}."]
    (folder/'scenario.md').write_text('\n'.join(header+lines)+'\n', encoding='utf-8')
    scenes = data['scenes']
    report = dict(timing=data['timing'], scenes=len(scenes), places=len(PLACES),
                  letters=''.join(s.get('letter','') for s in scenes), objects=[s['object'] for s in scenes if 'letter' in s],
                  games=list(GAMES.values()), speechClips=len(voice), speechCharacters=sum(map(len,voice.values())),
                  timecode=tc(data['totalFrames']), answerPauses=sum(b['role']=='answer' for s in scenes for b in s['beats']),
                  quizPauses=sum(b['role'] in ('guess', 'choose') for s in scenes for b in s['beats']),
                  output=folder.name)
    print(json.dumps(report, ensure_ascii=False))


if __name__ == '__main__':
    root = Path(sys.argv[1]) if len(sys.argv)>1 else (ROOT/'planning' if ROOT.is_dir() else Path('planning'))
    lengths = json.loads(Path(sys.argv[2]).read_text(encoding='utf-8')) if len(sys.argv)>2 else None
    save(root, lengths)
