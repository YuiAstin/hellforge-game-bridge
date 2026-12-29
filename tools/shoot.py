#!/usr/bin/env python3
"""Films shots of the game with OBS while the bridge plays them (obs/obs-watcher.ps1 and a game in a mission must be running).
  shoot.py obs <status|setup|start|stop|save> [name]     one word to the OBS watcher
  shoot.py list <shots.json>
  shoot.py take <shots.json> <shot> [--takes N] [--dry]  plays and records it N times (1), then makes a sheet of stills
A shots file: {"<shot>": {"about": "...", "before": [...], "steps": [...], "tail": 2}}. In before and steps a text is a bridge
command and a number is a wait in seconds; before is not filmed. HD2_OBS and HD2_CLIPS name other folders."""
import json, os, re, subprocess, sys, time
import bridgectl as b

O = os.environ.get('HD2_OBS') or os.path.join(os.path.dirname(b.W), 'obs')
CLIPS = os.environ.get('HD2_CLIPS') or os.path.join(os.path.dirname(b.W), 'clips')


def obs(word, name='', wait=30):
    """answers (ok, text) from the OBS watcher"""
    req, rep = os.path.join(O, 'request.txt'), os.path.join(O, 'reply.txt')
    try:
        if time.time() - os.stat(os.path.join(O, 'watcher-alive.txt')).st_mtime > 40:
            return False, 'the OBS watcher is not running (Start-obs-watcher.cmd)'
    except OSError:
        return False, 'the OBS watcher has never run (Start-obs-watcher.cmd)'
    n = max([0] + b.numbers(b.read(req)) + b.numbers(b.read(rep))) + 1
    with open(req, 'a') as f:
        f.write('%d %s %s\n' % (n, word, name))
    end = time.time() + wait
    while time.time() < end:
        for l in b.read(rep).splitlines():
            w = l.lstrip('\ufeff').split('\t', 2)
            if w[0] == str(n) and len(w) > 2:
                return w[1] == '0', w[2]
        time.sleep(0.2)
    return False, 'no answer from the OBS watcher in %d s' % wait


def play(steps, dry=False):
    for s in steps:
        if dry:
            print('   ', s if isinstance(s, str) else 'wait %.2f s' % s)
        elif isinstance(s, str):
            b.send([s])
        else:
            time.sleep(s)


def seconds(steps):
    return sum(s for s in steps if not isinstance(s, str))


def sheet(clip):
    """12 stills of a clip on one picture beside it"""
    to = os.path.splitext(clip)[0] + '-stills.jpg'
    try:
        t = float(subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', clip], capture_output=True, text=True).stdout)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', clip, '-vf', 'fps=%.4f,scale=640:-2,tile=4x3' % (12 / t), '-frames:v', '1', to], check=True, timeout=100)
        return os.path.basename(to), round(t, 1)
    except (OSError, ValueError, subprocess.SubprocessError) as e:
        return 'no stills (%s)' % type(e).__name__, None


def take(shots, name, n, dry):
    if name not in shots:
        return print('no such shot; there are: ' + ', '.join(shots))
    s = shots[name]
    print('%s: %s; %.0f s filmed' % (name, s.get('about', ''), seconds(s['steps']) + s.get('tail', 1)))
    if dry:
        for part in ('before', 'steps'):
            print('  ' + part)
            play(s.get(part, []), True)
        return
    if not b.running() or not b.alive()['mission']:
        return print('no game in a mission')
    for i in range(n):
        play(s.get('before', []))
        ok, text = obs('start', name)
        if not ok:
            return print(text)
        try:
            time.sleep(1)
            play(s['steps'])
            time.sleep(s.get('tail', 1))
        finally:
            ok, text = obs('stop', wait=60)
        m = re.match(r'recorded (\S+)', text)
        print(text, *(sheet(os.path.join(CLIPS, m.group(1))) if m else ()), flush=True)
        if not b.running():
            return print('the game has closed')


def main(a):
    if len(a) >= 2 and a[0] == 'obs':
        ok, text = obs(*a[1:3])
        print(('' if ok else 'FAILED: ') + text)
    elif len(a) >= 2 and a[0] == 'list':
        for k, v in json.load(open(a[1], encoding='utf-8')).items():
            print('%s: %s' % (k, v.get('about', '')))
    elif len(a) >= 3 and a[0] == 'take':
        n = int(a[a.index('--takes') + 1]) if '--takes' in a else 1
        take(json.load(open(a[1], encoding='utf-8')), a[2], n, '--dry' in a)
    else:
        print(__doc__)


if __name__ == '__main__':
    main(sys.argv[1:])
