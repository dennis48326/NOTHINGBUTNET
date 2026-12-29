#!/bin/bash
# two.sh start [ENV=v..] | do <line>.. | see <name> | alive | stop: a second copy with its own saves (analysis/tmp_saves) and pad file
cd "$(dirname "$0")/.."; PF=analysis/pad2.txt; c=$1; shift
case $c in
start) rm -f $PF; touch $PF; env NBA_SAVES="$(cygpath -w $PWD/analysis/tmp_saves)" NBA_PAD_FILE=$PF NBA_WINDOW=1280x960 "$@" nohup nba2k5/build/RelWithDebInfo/NothingButNet.exe --no-launcher > analysis/two.log 2>&1 & echo $! > analysis/two.pid;;
do) for l in "$@"; do echo "$l" >> $PF; done;;
see) f=analysis/shots/$1.bmp; rm -f $f; echo "shot:$f" >> $PF; for i in $(seq 90); do sleep .5; [ -s $f ] && break; done; sleep .7
 py -3 -c "
import sys,os
from PIL import Image
im=Image.open(sys.argv[1]).convert('RGB');im.thumbnail((640,480));im.save(sys.argv[1][:-3]+'png');os.remove(sys.argv[1])" $f;;
alive) kill -0 $(cat analysis/two.pid) 2>/dev/null && echo alive || echo DEAD;;
stop) kill $(cat analysis/two.pid);;
esac
