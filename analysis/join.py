"""join.py <out> <name>..: pictures of analysis/shots side by side, three a row."""
import sys
from PIL import Image
n=sys.argv[2:]; S=Image.new('RGB',(1920,480*((len(n)+2)//3)))
for i,q in enumerate(n): S.paste(Image.open('analysis/shots/%s.png'%q).resize((640,480)),(i%3*640,i//3*480))
S.save('analysis/shots/%s.png'%sys.argv[1])
