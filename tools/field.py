# where the game's code uses a field number: field.py <hex>; W = passed to the setter 0x3EA630, with the code before a write
import re,glob,sys
v=int(sys.argv[1],16); pat=re.compile(r'(push|mov .*,) 0x%X$'%v,re.I)
for p in sorted(glob.glob('generated/game/x86_recomp.*.cpp')):
    cur=None;L=[]
    def flush():
        for i,l in enumerate(L):
            if pat.search(l):
                nxt=[x for x in L[i+1:i+8] if ' call ' in x][:1]; w=bool(nxt) and '003EA630' in nxt[0]
                print(cur,'W' if w else 'r' if nxt and '003EA610' in nxt[0] else '?',l,'->',nxt)
                if w: print('      '+' ; '.join(x[9:] for x in L[max(0,i-9):i]))
    for l in open(p,errors='replace'):
        m=re.match(r'X86_FUNC\(__imp__sub_([0-9A-F]{8})\)',l)
        if m:
            if cur: flush()
            cur=m[1];L=[];continue
        m=re.match(r'\s*// ([0-9A-F]{8} .*)',l)
        if m and cur: L.append(m[1])
    if cur: flush()
