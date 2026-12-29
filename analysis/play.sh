#!/bin/bash
# play.sh start [exe env..] | do <line>.. (pad-file lines; "shot" = numbered picture) | stop
cd "$(dirname "$0")/.."; PF=analysis/pad.txt
case $1 in
start) rm -f $PF analysis/shots/p-*; touch $PF; NBA_PAD_FILE=$PF NBA_ICALL_STACK=1 nohup nba2k5/build/RelWithDebInfo/NothingButNet.exe > analysis/play.log 2>&1 & echo $! > analysis/play.pid;;
do) shift; for l in "$@"; do echo "$l" >> $PF; done;;
alive) kill -0 $(cat analysis/play.pid) 2>/dev/null && echo alive || echo DEAD;;
stop) kill $(cat analysis/play.pid); ;;
esac
