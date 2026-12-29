"""List library entry points that game .text calls (direct call/jmp rel32), with symbol names. argv: section name"""
import struct,re,sys,json,capstone
x=open('game_files/default.xbe','rb').read()
secs={}
S=[('.text',0x11000,0x1000,0x3B8674),('D3D',0x3C9680,0x3BA000,0x1F7A0),('DSOUND',0x3EC700,0x3DA000,0x26124),('XNET',0x42E1A0,0x41E000,0x150C8),('XONLINE',0x443280,0x434000,0x3D2A4),('XGRPH',0x42DD80,0x41D000,0x414),('XPP',0x483B80,0x478000,0x9574),('WMADEC',0x412AA0,0x401000,0x1B2D4)]
sym={}
for l in open('analysis/xbsymbols.txt'):
    m=re.match(r'(\w+?)__FUN__\w+?__(.*) = 0x([0-9a-f]+)',l.strip())
    if m: sym[int(m.group(3),16)]=m.group(2)
want=sys.argv[1]; tv,ts=[(s[1],s[1]+s[3]) for s in S if s[0]==want][0]
_,va,off,n=S[0]; t=x[off:off+n]; hits={}
for i in range(len(t)-5):
    if t[i] in(0xE8,0xE9):
        d=(va+i+5+struct.unpack_from('<i',t,i+1)[0])&0xffffffff
        if tv<=d<ts: hits.setdefault(d,[]).append(va+i)
for d in sorted(hits):
    print('%08X'%d,sym.get(d,'?'),len(hits[d]),' '.join('%X'%h for h in hits[d][:6]))
