#!/bin/bash
# Build, run each scene and produce a contact sheet.
cd "$(dirname "$0")"; PY=${PY:-python}
cmd //c benchmark.bat 2>&1 | grep -i -E "error|warning C4" ; rm -f output/*.ppm
for m in "$@"; do timeout 60 output/benchmark.exe $m | grep -v "^image [0-9]*$"; done
f=""; for m in "$@"; do case $m in burn) k="059 119 239";; tire) k="089 119 179";; circle) k="089 179 359";; traffic) k="179 239 299";; *) k="119 239 299";; esac; for i in $k; do f="$f output/${m}_$i.ppm"; done; done
$PY -I -X utf8 contact_sheet.py output/contact_sheet.png 3 ${RED:-2} $f
