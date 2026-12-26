#!/bin/bash
# One line of shots.txt, on the farm's machine: find Arnold, build the plug-in once, run the line, send back out/.
BUCKET=$1; JOB=$2; N=$3; T0=$(date +%s); say(){ echo "== $(($(date +%s)-T0)) s  $*"; }
export ARNOLD_ROOT=$(dirname $(dirname $(ls -d $CONDA_PREFIX/usr/autodesk/*/bin/kick $CONDA_PREFIX/bin/kick 2>/dev/null | grep mtoa | head -1)))
export PATH=$ARNOLD_ROOT/bin:$PATH LD_LIBRARY_PATH=$ARNOLD_ROOT/bin:$LD_LIBRARY_PATH
LINE=$(sed -n "${N}p" shots.txt); NAME=$(echo "$LINE" | cut -d' ' -f1); CMD=$(echo "$LINE" | cut -d' ' -f2-)
say "machine $(nproc) cores, $(free -g | awk '/Mem/{print $2}') GB, $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2), $(cat /sys/devices/virtual/dmi/id/product_name 2>/dev/null)"
if [ -f plugin/build.sh ]; then
  K=$(cat plugin/* | md5sum | cut -c1-12); export H5_PLUGIN=/var/tmp/h5/plug_$K
  if [ ! -f $H5_PLUGIN/ok ]; then mkdir -p $H5_PLUGIN; say "building the plug-in"; bash plugin/build.sh $H5_PLUGIN 2>&1 | tail -60; [ -f $H5_PLUGIN/ok ] || { say "BUILD FAILED"; exit 3; }; say "built"; fi
fi
OUT=$PWD/out/$NAME; export OUT; mkdir -p $OUT; say "$NAME: $CMD"
( while sleep 20; do tail -n 1 $OUT/*.log 2>/dev/null | cut -c1-150; done; ) & HB=$!
bash -c "$CMD" > $OUT/console.txt 2>&1; R=$?
pkill -P $HB 2>/dev/null; kill $HB 2>/dev/null; say "ended with code $R"; tail -n 12 $OUT/console.txt | cut -c1-300
aws s3 cp --only-show-errors --recursive $OUT "s3://$BUCKET/out/$JOB/$NAME/"; say "sent: $(cd $OUT; ls -s --block-size=K | tail -n +2 | tr '\n' ' ')"
exit $R
