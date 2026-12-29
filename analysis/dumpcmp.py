"""dumpcmp.py <tick> <tick2>..: which memory differs between analysis/live/a.<tick> and b.<tick> (NBA_NET_DUMP), and floats that change between ticks but agree"""
import sys, numpy as np
B=0x48D000
def ld(s,t): return np.fromfile(f'analysis/live/{s}.{t}',dtype='<u4')
for t in sys.argv[1:]:
    a,b=ld('a',t),ld('b',t); d=np.nonzero(a!=b)[0]; print('tick',t,len(d),'words differ')
    run=[]; 
    for i in d:
        if run and i-run[-1][1]<=16: run[-1][1]=i; run[-1][2]+=1
        else: run.append([i,i,1])
    print(' '.join(f'{B+4*s:X}-{B+4*e:X}({n})' for s,e,n in run[:400]))
