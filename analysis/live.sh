#!/bin/bash
# live.sh server [args] | start <who> [ENV=v..] | say <who> <line>.. | shot <who>.. | log <who> | stop <who>|server|all
# A server and copies of the game on this PC, driven by files (pad files as in play.sh). All in analysis/live.
cd "$(dirname "$0")/.."; R=$(cygpath -m "$PWD"); W=$R/analysis/live; F=${FOURTHDOWN:-/q/Claude/2K/nfl2k5}; S=$F/build/RelWithDebInfo; mkdir -p $W/data/games; c=$1; shift
stop() { [ -f $W/$1.pid ] && kill $(cat $W/$1.pid) 2>/dev/null; rm -f $W/$1.pid; }
case $c in
server) mkdir -p $W/data/games/nba2k5; cp $F/server/games/nba2k5/game.txt $W/data/games/nba2k5/
 (cd $W; exec $S/fourthdown-server.exe --bind 127.0.0.1 --data $W/data --verbose "$@") > $W/server.log 2>&1 & echo $! > $W/server.pid;;
start) n=$1; shift; mkdir -p $W/$n.save; : > $W/$n.pad
 env RECOMP_MUTE=1 NBA_NET_BIND=127.0.0.1 NBA_LIVE=127.0.0.1 NBA_NET_NAME=$n NBA_LIVE_KEY=$W/$n.key NBA_LIVE_TRACE=1 NBA_PAD_FILE=$W/$n.pad \
  NBA_SAVES=$W/$n.save NBA_WINDOW=640x480 "$@" nba2k5/build/RelWithDebInfo/NothingButNet.exe --no-launcher > $W/$n.log 2>&1 & echo $! > $W/$n.pid;;
say) n=$1; shift; for l in "$@"; do echo "$l" >> $W/$n.pad; done;;
shot) for n in "$@"; do rm -f $W/$n.bmp; echo "shot:$W/$n.bmp" >> $W/$n.pad; done
 for i in $(seq 40); do sleep .5; k=1; for n in "$@"; do [ -s $W/$n.bmp ] || k=0; done; [ $k = 1 ] && break; done; sleep .7
 py -3 -c "
import sys
from PIL import Image
w=sys.argv[1]; im=[Image.open(f'{w}/{n}.bmp').convert('RGB').resize((640,480)) for n in sys.argv[2:]]
o=Image.new('RGB',(640*len(im),480)); [o.paste(i,(640*k,0)) for k,i in enumerate(im)]; o.save(w+'/shot.png')" $W "$@";;
log) tail -${N:-25} $W/$1.log;;
stop) if [ "$1" = all ]; then for p in $W/*.pid; do stop $(basename $p .pid); done; else stop $1; fi;;
esac
