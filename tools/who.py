# callers of functions in the generated code: who.py <addr>... ; prints callers, and callers of small wrappers
import re,glob,sys
F={}
for p in glob.glob('generated/game/x86_recomp.*.cpp'):
    cur=None
    for l in open(p,errors='replace'):
        m=re.match(r'X86_FUNC\(__imp__sub_([0-9A-F]{8})\)',l)
        if m: cur=m[1]; F[cur]=[]; continue
        m=re.match(r'\s*// ([0-9A-F]{8} .*)',l)
        if m and cur: F[cur].append(m[1])
C={}
for k,v in F.items():
    for i in v:
        m=re.search(r'(?:call|j\w+) 0x([0-9A-F]{8})$',i)
        if m: C.setdefault(m[1],[]).append((k,i[:8]))
def show(a,d=0,seen=set()):
    for k,at in C.get(a,[])[:12]:
        if k==a: continue
        print('  '*d+f'{a} <- {k} at {at} ({len(F[k])} instr)')
        if d<3 and k not in seen: seen.add(k); show(k,d+1,seen)
for a in sys.argv[1:]: print('##',a); show('%08X'%int(a,16))
