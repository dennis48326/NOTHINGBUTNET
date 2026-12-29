#!/bin/bash
cd "$(dirname "$0")/../nba2k5"; cmake --build build --config RelWithDebInfo --parallel --target nba2k5 > ../analysis/build.log 2>&1; r=$?; grep -E " error |error C|LNK[0-9]+|NothingButNet.exe$" ../analysis/build.log | sort -u | head -20; exit $r
