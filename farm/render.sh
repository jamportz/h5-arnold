#!/bin/bash
# render.sh SHOT [more arguments for kick]: one USD shot, by kick and our plug-in alone. SCENES=first_design takes it from the first design's folder.
S=$1; shift; HERE=$PWD; cd $OUT
date -u +%H:%M:%S; time kick -i $HERE/${SCENES:-scenes}/shots/$S.usda -l $H5_PLUGIN -dw -dp -nstdin -v 4 -logfile $OUT/$S.log -set options.asset_searchpath $HERE/scenes/tex "$@"; R=$?
date -u +%H:%M:%S; grep -E "h5\]|ERROR|WARNING" $OUT/$S.log | cut -c1-200 | head -40; grep -E "render done in|frame time|license checkout|peak CPU" $OUT/$S.log; exit $R
