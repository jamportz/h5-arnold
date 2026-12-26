#!/bin/bash
# build.sh: compiles thing.cpp against the Arnold in $ARNOLD_ROOT, into starter/built
set -e; cd "$(dirname "$0")"; mkdir -p built
g++ -std=c++17 -O3 -march=x86-64-v3 -ffast-math -fPIC -w -I$ARNOLD_ROOT/include -I$ARNOLD_ROOT/include/arnold -shared -o built/thing.so thing.cpp -L$ARNOLD_ROOT/bin -lai -lpthread
ls -l built
