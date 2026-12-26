#!/bin/bash
# views.sh SHOT: every camera of one shot, from one load of it (plugin/views.cpp)
S=$1; shift; HERE=$PWD; cd $OUT
date -u +%H:%M:%S; time $H5_PLUGIN/views $HERE/scenes/shots/$S.usda $OUT/$S.log options.asset_searchpath=$HERE/scenes/tex "$@"; R=$?
date -u +%H:%M:%S; grep -E "h5\]|ERROR|WARNING" $OUT/$S.log | cut -c1-200 | head -40; grep -E "render done in|frame time|license checkout|peak CPU" $OUT/$S.log; ls -la $OUT; exit $R
