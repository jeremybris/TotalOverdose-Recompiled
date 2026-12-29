# picture times on screen and late frames between two moments: pace.py <from> <to> <log>...
import re,sys,statistics as st
lo,hi=float(sys.argv[1]),float(sys.argv[2])
for p in sys.argv[3:]:
    h={};title=[];late=[];fps=[];flush=[]
    for l in open(p,errors='replace'):
        m=re.match(r'\[ *([\d.]+)\]',l)
        if not m or not lo<=float(m[1])<=hi: continue
        if 'on screen for' in l:
            for a,n in re.findall(r'(\d+)ms x(\d+)',l): h[int(a)]=h.get(int(a),0)+int(n)
        if m2:=re.search(r'late title frame: ([\d.]+)',l): title.append(float(m2[1]))
        if m2:=re.search(r'late frame: ([\d.]+)',l): late.append(float(m2[1]))
        if m2:=re.search(r'perf: ([\d.]+) fps',l): fps.append(float(m2[1]))
        if m2:=re.search(r'flush ([\d.]+) copy',l): flush.append(float(m2[1]))
    n=sum(h.values()) or 1
    print(f"{p}: fps mean {st.mean(fps):.1f} min {min(fps):.1f} | wait/frame {st.mean(flush):.2f} ms | pictures {n}: <=8ms {100*sum(v for k,v in h.items() if k<=8)/n:.0f}%, 9-16ms {100*sum(v for k,v in h.items() if 9<=k<=16)/n:.0f}%, >16ms {100*sum(v for k,v in h.items() if k>16)/n:.1f}% | late title {len(title)} max {max(title,default=0)} | late {len(late)} max {max(late,default=0)}")
