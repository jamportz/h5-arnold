#!/bin/bash
# many.sh SHOT...: several small shots one after another on the same machine
for s in "$@"; do bash farm/render.sh $s || exit 1; rm -f $OUT/$s.stats.json; done
