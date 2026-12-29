# prints the instructions of functions from the generated code: fn.py <addr>...; or fn.py -g <regex> to find functions
import re,sys,glob
F={}
for p in glob.glob('generated/game/x86_recomp.*.cpp'):
    cur=None
    for l in open(p,errors='replace'):
        m=re.match(r'X86_FUNC\(__imp__sub_([0-9A-F]{8})\)',l)
        if m: cur=m[1]; F[cur]=[]; continue
        m=re.match(r'\s*// ([0-9A-F]{8} .*)',l)
        if m and cur: F[cur].append(m[1])
if sys.argv[1]=='-g':
    r=re.compile(sys.argv[2])
    for k in sorted(F):
        for i in F[k]:
            if r.search(i): print(k,'|',i)
else:
    for a in sys.argv[1:]:
        k='%08X'%int(a,16); print('=====',k); print('\n'.join(F.get(k,['none'])))
