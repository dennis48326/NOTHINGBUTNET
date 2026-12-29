#!/bin/bash
# tomatch.sh [extra pad lines..]: start the game and play into a quick game (about 90 s, needs a saved profile)
cd "$(dirname "$0")/.."; analysis/play.sh start; sleep 8
analysis/play.sh do start wait:2500 start wait:2500 start wait:2500 start wait:5000 start wait:4000 start wait:4000 start wait:6000 a wait:4000 a wait:5000 right wait:1500 start wait:4000 start wait:3000 start wait:25000 start wait:2500 start wait:2500 start wait:2500 a wait:2000 a wait:3000 "$@"
