#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p output
: "${DXC:=dxc}"
passes="Advect Curl Confine Diverge Clear1 Jacobi Project Predict Transport TrailStep OccTrail OccFine Noise Light Ambient MarchCS Compose ComposeOut"
for pass in $passes; do
  "$DXC" -nologo -T cs_6_0 -O3 -E "$pass" -Fh "output/$pass.h" -Vn "g_$pass" fumee.hlsl
done
for pass in $passes; do echo "#include \"output/$pass.h\""; done > shaders.h
