#!/usr/bin/env python3
"""The short round of the development notes, section 3, with the same steps on every machine: the
launcher, the opening up to its first battle, the flights to Valua and to Glacia with ship traffic, a
random battle and the ship battle, a save made and loaded, a save state made and loaded. Each step runs
plain and again with every look on at --fps 60. About 45 minutes at real speed (a Steam Deck, 2026-12-27).

Windows, from this checkout, with the download unpacked anywhere:

    py -3 tools\\run\\round.py --game C:\\test\\SkiesEternal\\skies-eternal.exe --disc "C:\\path\\disc.rvz" ^
        --save "C:\\path\\8P-GEAE-SA_LEGENDS.001.gci" --work C:\\test\\round

It opens windows, so it needs the signed-in user's desktop: a program started over SSH on Windows has none
(start it there, or as a scheduled task of that user that runs only when they are signed in). On a Steam
Deck in Game Mode, start it with systemd-run --user, DISPLAY=:0 and SteamDeck=1 (docs/steam-deck.md).

Needs:
  - Python 3.8 or newer, nothing else to install, and tools/routes from this checkout (the inputs).
  - --disc: the player's own US disc image. It is only read.
  - --save: a .gci of a save on the world map with the ship (the Valuan patrol still stops ours).
    It is copied, never written. It isn't in git and must not be: any player's card has one, in <user
    folder>/USA/Card A, or save on the world map with --save-anywhere. Without it only the launcher and the
    opening run, and the rest are listed as skipped.
  - --font is optional: the free console font is built in.

Writes only under --work (default build/round): results.txt (a line a step, then ROUNDDONE), summary.json
(exit codes, seconds, game ticks a second and late pictures), a folder a step with run.log (seconds since
its start before each line) and pictures, and settings, shader caches, cards and states of the test's own
(RECOMPLAUNCHER_DATA, --card-dir). The player's folder is not used. The pictures, cards and states hold
the disc's data: keep them out of git. A path with a space and an accent in --work tests those as well.

--only launcher,opening,valua,glacia,battle,ship,save,state and --sets plain,looks pick steps. A step is
BAD when it crashes, logs an error, runs into its limit or lacks a picture; look at the pictures too.
The picture stops for each one saved, so count a few late ones a step as the test's own."""
import argparse, json, os, re, shutil, struct, subprocess, sys, threading, time
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE)); R = os.path.join(ROOT, 'tools', 'routes')
WIN = os.name == 'nt'
LOOKS = '--cel-shade --bloom --god-rays --weather --real-clouds --rocks --fps 60'.split()
def text(n): return open(os.path.join(R, n)).read().strip()
def w32(f): return '0x%08X' % struct.unpack('>I', struct.pack('>f', f))[0]
def place(path, x, y, z, heading, first=2440, last=2700):
    """The world map's ship held at a spot for the frames given, then let go."""
    with open(path, 'w') as f:
        for off, v in ((0x38, w32(x)), (0x3C, w32(y)), (0x40, w32(z)), (0x48, '0x%08X' % heading)):
            f.write('%d-%d 32 [0x80347450]+0x%X %s\n' % (first, last, off, v))
def window_in_game_mode(stop):
    """Game Mode shows only windows tagged with an app it has in front (docs/steam-deck.md)."""
    if WIN or not shutil.which('xdotool'): return
    e = dict(os.environ, DISPLAY=os.environ.get('DISPLAY', ':0'))
    def out(*c): return subprocess.run(c, env=e, capture_output=True, text=True).stdout
    app = re.search(r'=\s*(\d+)', out('xprop', '-root', 'GAMESCOPECTRL_BASELAYER_APPID'))
    if not app: return
    for _ in range(120):
        if stop.is_set(): return
        w = out('xdotool', 'search', '--name', '^Skies Eternal$').split()
        if w:
            for _ in range(3): out('xprop', '-id', w[-1], '-f', 'STEAM_GAME', '32c', '-set', 'STEAM_GAME', app[1]); time.sleep(.5)
            return
        time.sleep(.25)
class Round:
    def __init__(s, a):
        s.a = a; s.work = os.path.abspath(a.work); os.makedirs(s.work, exist_ok=True); s.sum = {}
    def say(s, t):
        print(t, flush=True)
        with open(os.path.join(s.work, 'results.txt'), 'a', encoding='utf-8') as f: f.write(t + '\n')
    def run(s, name, frames, args, card=None, caps=(), env=None, limit=420, data='data', base=True, want=()):
        O = os.path.join(s.work, name); shutil.rmtree(O, ignore_errors=True); os.makedirs(O)
        c = card or os.path.join(O, 'card'); os.makedirs(c, exist_ok=True)
        D = os.path.join(s.work, data); os.makedirs(D, exist_ok=True)
        cmd = [s.a.game]
        if base:
            cmd += ['--disc', s.a.disc] + (['--font', s.a.font] if s.a.font else []) + ['--mute', '--card-dir', c, '--frames', str(frames)]
        cmd += args
        if caps: cmd += ['--capture', ','.join(map(str, caps)), '--capture-dir', O]
        e = dict(os.environ, RECOMPLAUNCHER_DATA=D)
        if not WIN: e['MESA_SHADER_CACHE_DIR'] = os.path.join(D, 'mesa'); os.makedirs(e['MESA_SHADER_CACHE_DIR'], exist_ok=True)
        e.update(env or {}); t0 = time.time(); lines = []; stop = threading.Event(); killed = False
        p = subprocess.Popen(cmd, env=e, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, cwd=O)
        threading.Thread(target=window_in_game_mode, args=(stop,), daemon=True).start()
        def read():
            with open(os.path.join(O, 'run.log'), 'w', encoding='utf-8') as f:
                for l in p.stdout:
                    l = l.decode('utf-8', 'replace').rstrip(); t = time.time() - t0; lines.append((t, l)); f.write('%8.2f %s\n' % (t, l)); f.flush()
        r = threading.Thread(target=read, daemon=True); r.start()
        try: p.wait(limit)
        except subprocess.TimeoutExpired: killed = True; p.kill(); p.wait()
        stop.set(); r.join(10); secs = time.time() - t0; own = os.path.join(D, 'skies-eternal.log')
        if len(lines) < 5 and os.path.exists(own):  # Windows without a console stream (docs/windows.md)
            with open(own, encoding='utf-8', errors='replace') as f: lines += [(0, l.rstrip()) for l in f]
            shutil.copy(own, os.path.join(O, 'run.log'))
        bad = [l for _, l in lines if re.search(r'\[(ERROR|FATAL)|Unhandled|access violation|device lost', l, re.I) and 'Device was destroyed' not in l]  # the last is the normal end
        miss = [w for w in want if not any(re.search(w, l) for _, l in lines)]
        pics = len([f for f in os.listdir(O) if f.endswith('.png')])
        ok = p.returncode == 0 and not killed and not bad and not miss and pics >= len(caps)
        q = {'ok': ok, 'exit': p.returncode, 'killed': killed, 'seconds': round(secs, 1), 'frames': frames, 'errors': len(bad), 'missing': miss, 'pictures': pics}
        q.update(s.timing(lines)); s.sum[name] = q
        with open(os.path.join(s.work, 'summary.json'), 'w') as f: json.dump(s.sum, f, indent=1)
        s.say('%-4s %-16s exit %s %.0fs%s, %d errors%s%s %s' % ('ok' if ok else 'BAD', name, p.returncode, secs, ' STOPPED BY THE LIMIT' if killed else '', len(bad),
              ' missing ' + repr(miss) if miss else '', ' only %d of %d pictures' % (pics, len(caps)) if pics < len(caps) else '', json.dumps(q.get('speed', ''))))
        for l in bad[:4]: s.say('       ' + l[:220])
        return O, lines
    def timing(s, lines):
        """Ticks a second between the stats lines (every 150 ticks), and in-between pictures that came too late."""
        B = []
        for t, l in lines:
            m = re.search(r"(\d+) ticks' in-between pictures: (\d+) blended .*?(\d+) made too late", l)
            if m: B.append((t, int(m[1]), int(m[2]), int(m[3])))
        v = [(round(b[1] / (b[0] - a[0]), 1), b[2], b[3]) for a, b in zip(B, B[1:]) if b[0] > a[0]]
        if not v: return {}
        gov = [l.split('] ', 1)[-1][:150] for _, l in lines if re.search(r'a tick now|trying \d+ picture|march: ', l)]
        return {'speed': {'ticks_a_second': [min(x[0] for x in v), round(sum(x[0] for x in v) / len(v), 1)], 'pictures': sum(x[1] for x in v), 'late': sum(x[2] for x in v)},
                'each': v, 'governor': gov[:40]}
    def go(s):
        only = set(s.a.only.split(',')) if s.a.only else None
        for st in s.a.sets.split(','):
            L = LOOKS if st == 'looks' else []; E = {'SKIES_FPS': 'stats=150'}; n = lambda x: st + '-' + x
            use = lambda x: (only is None or x in only) and (s.a.save or x in ('launcher', 'opening') or s.say('skip %s: no --save' % n(x)))
            W = ['--widescreen'] + L; load = not s.a.save or ['--import-card', s.a.save, '--press', text('load-save.txt')]
            if use('launcher'):
                D = os.path.join(s.work, n('launch-data')); shutil.rmtree(D, ignore_errors=True); os.makedirs(D)
                with open(os.path.join(D, 'launcher.ini'), 'w', encoding='utf-8') as f: f.write('disc = %s\n' % s.a.disc + ('font = %s\n' % s.a.font if s.a.font else ''))
                ids = ['cel_shade'] + (['bloom'] if st == 'looks' else [])
                for k, body in (('first', 'deck graphics\nset cel_shade on\nwait 1\ncapture %s\nexpect ready\nwith --frames 900\nsail\n'), ('again', 'deck graphics\nexpect set cel_shade on\nwait 1\ncapture %s\nexpect ready\nstay\n')):
                    sc = os.path.join(s.work, n('launch-%s.txt' % k)); pic = os.path.join(s.work, n('launch-%s.png' % k))
                    with open(sc, 'w', encoding='utf-8') as f: f.write(body % pic)
                    s.run(n('launcher-' + k), 0, ['--launcher', '--launcher-script', sc, '--mute'], base=False, data=n('launch-data'), limit=150, want=['every line is done'])
            if use('opening'):
                s.run(n('opening'), 7410, W + ['--press', text('opening-pirate-isle.txt'), '--cheat', os.path.join(R, 'opening-antonio-battle.cheat')], caps=(900, 1600, 2300, 3000, 3700, 4400, 5100, 5900, 6700, 7400), env=E)
            for k, at, to in (('valua', (1476, 55, 3010, 0), 'skyto 900 4060 50 55\nhold - 0 127 60\nmash A 500'), ('glacia', (2883, 60, -1900, 0), 'sailto 2883 -3300 150')):
                if use(k):
                    ch = os.path.join(s.work, k + '.cheat'); ap = os.path.join(s.work, k + '.ap'); place(ch, *at)
                    with open(ap, 'w') as f: f.write('at 2710\n%s\nwait 600\n' % to)
                    s.run(n(k), 5000, W + load + ['--ship-traffic=busy', '--no-encounters', '--cheat', ch, '--autopilot', ap], caps=range(2500, 5000, 250), env=dict(E, SKIES_SHIP_TRAFFIC='log'), want=['skies::autopilot'])
            if use('battle'):
                sky = os.path.join(s.work, 'sky.ap')
                with open(sky, 'w') as f: f.write('at 2420\nsail 9000 guard\n')
                s.run(n('battle'), 4300, W + load + ['--encounters-from', '2500', '--encounter-rate', '1,4', '--invincible-from', '2500', '--autopilot', sky], caps=(2450, 2900, 3300, 3700, 4100, 4280), env=E)
            if use('ship'):
                s.run(n('ship'), 4600, W + ['--import-card', s.a.save, '--press', text('first-ship-battle.txt'), '--cheat', os.path.join(R, 'first-ship-battle.cheat'), '--invincible'], caps=(2600, 3100, 3500, 3900, 4300, 4580), env=E)
            if use('save'):
                C = os.path.join(s.work, n('save-card')); shutil.rmtree(C, ignore_errors=True)
                s.run(n('save'), 4000, W + ['--import-card', s.a.save, '--press', text('save-menu.txt'), '--cheat', os.path.join(R, 'save-menu.cheat'), '--no-encounters'], card=C, caps=(2700, 3100, 3700, 3980), env=E)
                s.say('     card: ' + ', '.join('%s %d %s' % (f, os.path.getsize(os.path.join(p, f)), time.strftime('%H:%M:%S', time.localtime(os.path.getmtime(os.path.join(p, f))))) for p, _, fs in os.walk(C) for f in fs))
                s.run(n('load'), 2900, W + ['--press', text('load-save.txt'), '--no-encounters'], card=C, caps=(2250, 2850), env=E)
            if use('state'):
                f = os.path.join(s.work, n('a.state'))
                s.run(n('state-save'), 2800, W + load + ['--no-encounters'], caps=(2690, 2790), env=dict(E, SKIES_STATE='save=2700:%s,notice=1,trace=1' % f))
                s.run(n('state-load'), 2800, W + ['--no-encounters'], env=dict(E, SKIES_STATE='load=200:%s,notice=1' % f), caps=(2790,), want=['skies::state'])
        b = [k for k, v in s.sum.items() if not v['ok']]
        s.say('ROUNDDONE %d of %d ok%s' % (len(s.sum) - len(b), len(s.sum), '; not ok: ' + ', '.join(b) if b else ''))
a = argparse.ArgumentParser(); a.add_argument('--game', required=True); a.add_argument('--disc', required=True); a.add_argument('--font'); a.add_argument('--save'); a.add_argument('--only'); a.add_argument('--sets', default='plain,looks'); a.add_argument('--work', default=os.path.join(ROOT, 'build', 'round'))
a = a.parse_args(); a.game, a.disc = os.path.abspath(a.game), os.path.abspath(a.disc); a.font = a.font and os.path.abspath(a.font); a.save = a.save and os.path.abspath(a.save)
sys.stdout.reconfigure(errors='replace')
Round(a).go()
