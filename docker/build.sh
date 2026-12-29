#!/bin/sh
# Runs in the container: copies the app in, builds it there, copies the results to /src/out.
set -e
rm -rf /work/hanami; mkdir -p /work/hanami /src/out
cd /src && cp -r app.c app.h screen.inc dither.inc hand.inc visitors.inc presets.inc fm1.toml words.tsv dsp tests docs /work/hanami/
cd /work/fm1-base
case "$1" in
host) python3 tools/build.py ../hanami --host
      cd /work/hanami; mkdir -p shots; bad=0
      cc -O2 -ffp-contract=off -DPLAT_HOST -Idsp -I../fm1-base/include -o eng_test tests/eng_test.c dsp/eng.c -lm
      for i in 1 2 3 4 5 6 7; do ./eng_test $i > e$i.txt & done; wait; cat e?.txt; ! grep -q FAIL e?.txt || bad=1
# every script in a simulator of its own, side by side
      for t in tests/*.txt; do n=$(basename $t .txt); mkdir -p run/$n
          ( cd run/$n; ../../build/host/helm-ito_host ../../$t . > log 2>&1; echo $? > rc ) & done; wait
      for d in run/*; do echo "== $d"; cat $d/log; [ "$(cat $d/rc)" = 0 ] || bad=1; cp $d/*.png $d/*.wav shots/ 2>/dev/null || true; done
      rm -rf /src/out/shots; cp -r shots /src/out/; exit $bad ;;
manual) cp -r /src/manual /work/hanami/; python3 tools/build.py ../hanami --host > /dev/null
      rm -rf /src/out/manual; python3 /work/hanami/manual/make.py film /src/out/manual /work/hanami/build/host/helm-ito_host ;;
web)  python3 tools/build.py ../hanami --web; find /work/hanami/build -maxdepth 2 | head -40; W=$(dirname $(find /work/hanami/build -name index.html | head -1)); mkdir -p /src/out/web; rm -rf /src/out/web/*; cp -r $W/. /src/out/web/ ;;
release) python3 tools/build.py ../hanami --release "$2"; cp /work/hanami/build/*.fwsc /src/out/ ;;       # a numbered version, as in: release 1.0.1
*)    python3 tools/build.py ../hanami; cp /work/hanami/build/*.fwsc /src/out/ ;;
esac
