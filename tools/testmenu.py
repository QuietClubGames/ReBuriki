"""Drive the arcade's operator Test menu headless (no window), for tests.

  testmenu.py <name> <main-menu downs> [step ...] [--frames N] [--after N] [--exe FILE] [--nvram-in FILE]

Presses Test at frame 1500, moves the main menu's cursor down <downs> times (EXIT is 7) and presses the
L button (button 1) to enter that page. Each further step is one press, 40 frames apart, starting at frame
2000: u d l r (the stick), a b c x (buttons 1-4), s (start), or a number to wait that many frames.
--after N plays N more frames after the last step, saving a picture every 60 (to see what leaving does).
--nvram-in FILE starts from a copy of that save memory instead of a blank one.

Saves the picture after every step to work/tm_<name>/, the save memory to work/tm_<name>/nvram.bin and
what the game printed to work/tm_<name>/run.log, and prints how the run ended.
"""
import os, shutil, subprocess, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
recomp = os.path.join(root, 'recomp')
args = sys.argv[1:]

def opt(flag, default=None):
    if flag in args:
        i = args.index(flag)
        v = args[i + 1]
        del args[i:i + 2]
        return v
    return default

frames = opt('--frames')
after = int(opt('--after', '0'))
exe = opt('--exe', os.path.join(recomp, 'buriki.exe'))
nvram_in = opt('--nvram-in')
name, downs, steps = args[0], int(args[1]), args[2:]

keys = {'u': 'p1up', 'd': 'p1down', 'l': 'p1left', 'r': 'p1right', 'a': 'p1b1', 'b': 'p1b2', 'c': 'p1b3',
        'x': 'p1b4', 's': 'p1start'}
script = ['1500=test', '1510=']
t = 1650
for _ in range(downs):
    script += ['%d=p1down' % t, '%d=' % (t + 6)]
    t += 30
t += 30
dumps = []
if frames is None:
    script += ['%d=p1b1' % t, '%d=' % (t + 6)]
    dumps.append(t - 2)
    t = max(t + 60, 2000)
    dumps.append(t - 2)
    for s in steps:
        if s.isdigit():
            t += int(s)
        else:
            script += ['%d=%s' % (t, keys[s]), '%d=' % (t + 6)]
            t += 40
        dumps.append(t - 2)
    for _ in range(after // 60):
        t += 60
        dumps.append(t - 2)
    frames = t + 20
frames = int(frames)
dumps.append(frames - 1)

out = os.path.join(root, 'work', 'tm_' + name)
os.makedirs(out, exist_ok=True)
for f in os.listdir(out):
    if f.endswith('.bmp'):
        os.remove(os.path.join(out, f))
nv = os.path.join(out, 'nvram.bin')
if os.path.exists(nv):
    os.remove(nv)
if nvram_in:
    shutil.copyfile(nvram_in, nv)
cmd = [exe, '--headless', '--no-sound', '--frames', str(frames), '--nvram', nv, '--dump-dir', out,
       '--dump-frames', ','.join(str(d) for d in sorted(set(dumps))), '--input-script', ';'.join(script)]
log_path = os.path.join(out, 'run.log')
with open(log_path, 'w') as log:
    try:
        r = subprocess.run(cmd, cwd=recomp, stderr=log, stdout=subprocess.DEVNULL, timeout=300)
        code = r.returncode
    except subprocess.TimeoutExpired:
        code = 'timeout (still running after 300 s, stopped)'
print('exit', code, '| frames asked', frames, '| pictures', len([f for f in os.listdir(out) if f.endswith('.bmp')]))
print('script:', ';'.join(script))
for line in open(log_path, errors='replace'):
    if line.startswith(('[stop]', '[reset]', '[FATAL]', '[fatal]', '[CRASH]', '[nvram]')) or 'FATAL' in line or 'fatal' in line:
        print(' ', line.rstrip())
print('nvram written' if os.path.exists(nv) else 'no nvram file was written')
