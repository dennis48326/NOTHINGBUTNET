#!/bin/bash
# liveto.sh menu <who>.. | create <who> [lines after..] | opti <who>: from the start to Xbox Live's menu, to an open match, to the matches found
cd "$(dirname "$0")/.."; L=analysis/live.sh; c=$1; shift
case $c in
menu) for n in "$@"; do bash $L say $n start wait:3000 start wait:4000 start wait:4000 up wait:700 a wait:3000 down wait:600 a wait:7000; done;;
create) n=$1; shift; bash $L say $n a wait:3000 up wait:700 a wait:4000 "$@" start wait:5000;;
opti) bash $L say $1 a wait:3000 down wait:700 a wait:4000 start wait:5000;;
esac
# liveto.sh match: Ann opens a match, Bob finds and challenges, both in Xbox Live's menu; ends in the game with random pads
if [ $c = match ]; then T=analysis/liveto.sh
 bash $T create Ann; sleep 15; bash $T opti Bob; sleep 17; bash $L say Bob a wait:1500 a wait:1000; sleep 6; bash $L say Ann x wait:1500 a wait:2500 a wait:1000; sleep 26
 bash $L say Bob lt wait:800 lt wait:800; sleep 4; bash $L say Bob start wait:2000; bash $L say Ann start wait:2000; sleep 45
 bash $L say Bob start wait:2000 start wait:2000 random:${RB:-7}; bash $L say Ann start wait:2000 start wait:2000 random:${RA:-11}
fi
# liveto.sh street: the same for a street game Bob opens, up to where the players are chosen (extra keys for the create screen after it)
if [ $c = street ]; then T=analysis/liveto.sh
 bash $T create Bob right wait:800 "$@"; sleep 17; bash $L say Ann a wait:3000 down wait:700 a wait:4000 start wait:5000 a wait:1500 a wait:1000; sleep 22
 bash $L say Bob x wait:1500 a wait:2500 a wait:1000; sleep 26; bash $L say Ann start wait:2000;bash $L say Bob start wait:2000; sleep 6; bash $L say Ann start wait:4000;bash $L say Bob start wait:4000; sleep 8
 for i in 1 2 3 4; do bash $L say Ann a wait:900 down wait:900; bash $L say Bob a wait:900 down wait:900; done; sleep 14
fi
# liveto.sh 247: both choose their saved 24/7 player, Ann challenges Bob, Bob accepts (from the online menu)
if [ $c = 247 ]; then
 for n in Ann Bob; do bash $L say $n down wait:700 a wait:5000 a wait:5000 a wait:5000; done; sleep 20
 bash $L say Ann a wait:1500 a wait:1000; sleep 8; bash $L say Bob x wait:1500 a wait:2500 a wait:1000
fi
