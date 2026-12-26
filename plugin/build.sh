#!/bin/bash
# build.sh OUTDIR: compiles the plug-in against the Arnold that is installed
set -e
CXX=$(command -v x86_64-conda-linux-gnu-g++ || command -v g++)
F="-std=c++17 -O3 -march=x86-64-v3 -ffast-math -fPIC -w -I$ARNOLD_ROOT/include -I$ARNOLD_ROOT/include/arnold"
$CXX $F -c -o $1/h5.o plugin/h5.cpp
$CXX -shared -o $1/h5.so $1/h5.o -L$ARNOLD_ROOT/bin -lai -lpthread; rm $1/*.o
$CXX -std=c++17 -O2 -w -I$ARNOLD_ROOT/include -I$ARNOLD_ROOT/include/arnold -o $1/views plugin/views.cpp -L$ARNOLD_ROOT/bin -lai -Wl,--allow-shlib-undefined
touch $1/ok; ls -l $1
