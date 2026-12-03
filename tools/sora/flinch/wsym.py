# s319 flinch2: helpers for watch_probe.c (research only).
#   wsym.py env <totk.map> [guest_fn_for_X2] [guest_fn_for_X3]   -> prints --env lines for run_game.py
#   wsym.py sym <totk.map> <log>                                  -> the log's "watch:" lines with exe RVAs named
# Names: the lifted function f_70XXXXXXXX = guest main+0xXXXXXXX (main = 0x7000000000).
import bisect, re, sys

def load(mp):
    syms = {}
    for ln in open(mp, encoding='utf-8', errors='replace'):
        m = re.match(r'^([0-9a-f]{8}) [0-9a-f]+\s+\S+\s+(\S+)$', ln.rstrip())
        if m:
            a = int(m.group(1), 16)
            if a:
                syms.setdefault(a, m.group(2))
    addrs = sorted(syms)
    return syms, addrs

def name(syms, addrs, r):
    i = bisect.bisect_right(addrs, r) - 1
    if i < 0: return hex(r)
    n = syms[addrs[i]]
    if n.startswith('f_70'): n = 'main+' + hex(int(n[2:], 16) - 0x7000000000)
    return '%s+%x' % (n, r - addrs[i])

if sys.argv[1] == 'env':
    syms, addrs = load(sys.argv[2])
    inv = {v: k for k, v in syms.items()}
    out = ['TOTK_W_LINKPOS=%x' % inv['sora_totk_link_pos'], 'TOTK_W_READABLE=%x' % inv['mem_guest_readable']]
    for k, g in zip(('X2', 'X3'), sys.argv[3:5]):
        if g and g != '-':
            out.append('TOTK_W_%s=%x' % (k, inv['f_%x' % (0x7000000000 + int(g, 16))]))
    print(' '.join('--env ' + o for o in out))
else:
    syms, addrs = load(sys.argv[2])
    for ln in open(sys.argv[3], encoding='utf-8', errors='replace'):
        if 'watch:' not in ln: continue
        if ' EV ' in ln and '|' in ln:
            head, fr = ln.rstrip().split('|', 1)
            parts = []
            for t in fr.split():
                if t.startswith('?'): parts.append(t)
                else: parts.append(name(syms, addrs, int(t, 16)))
            print(head + '| ' + ' < '.join(parts))
        else:
            print(ln.rstrip())
