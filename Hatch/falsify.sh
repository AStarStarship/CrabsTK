#!/usr/bin/env bash
# Hatch/falsify.sh — automated falsification probes for the CrabsTK seam harness.
#
# Automates design §12.2: for each module, mutate ONE live assertion, assert the
# debug binary exits non-zero (the check is really live), restore it, and assert
# the binary exits 0 again. Any probe that fails to catch its mutant, or fails
# to return green after restore, is reported as a FAIL.
#
# Usage:  Hatch/falsify.sh <cmake-build-dir> [module ...]
#   <cmake-build-dir>  a build tree configured from _Seams (e.g. one with the
#                      CrabsTK_<Mod>_dbg targets). Required.
#   [module ...]       optional subset; default = all six probed modules.
set -u
BUILD=${1:?usage: Hatch/falsify.sh <cmake-build-dir> [module ...]}
[ -d "$BUILD" ] || { echo "no such build dir: $BUILD"; exit 2; }
shift || true
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT" || exit 2
TMP=$(mktemp -d "${TMPDIR:-/tmp}/falsify.XXXXXX")
CUR=""; RESTORE=""
trap 'if [ -n "$RESTORE" ] && [ -f "$TMP/$CUR.bak" ]; then cp "$TMP/$CUR.bak" "$RESTORE"; fi; rm -rf "$TMP"' EXIT

# module | test file | exact old | exact new
PROBES=(
"Data@@_Seams/Data/03.Dataset.hxx@@decoded.sequence != 89 || TReaderClose(reader) != RecordOK)@@decoded.sequence != 90 || TReaderClose(reader) != RecordOK)"
"Plot@@_Seams/Plot/02.Plot.hxx@@fig.Width() != 200@@fig.Width() != 201"
"IPC@@_Seams/IPC/02.Ring.hxx@@sizeof(IUC) == 4@@sizeof(IUC) == 8"
"Env@@_Seams/Env/01.Core.hxx@@table.count == 7)@@table.count == 8)"
"Math@@_Seams/Math/01.Core.hxx@@_DCheckClose(c[0], 58.0, 1e-12, \"GemmRR 2x3*3x2 c[0]\");@@_DCheckClose(c[0], 59.0, 1e-12, \"GemmRR 2x3*3x2 c[0]\");"
"Forms@@_Seams/Forms/01.Core.hxx@@_DCheck(edit.Length() == 5, \"Start reports the bound length\");@@_DCheck(edit.Length() == 6, \"Start reports the bound length\");"
)

want=" $* "
PASS=0; FAIL=0
for entry in "${PROBES[@]}"; do
  mod=${entry%%@@*}; rest=${entry#*@@}; file=${rest%%@@*}; rest2=${rest#*@@}; old=${rest2%%@@*}; new=${rest2#*@@}
  if [ "$#" -gt 0 ] && [[ "$want" != *" $mod "* ]]; then continue; fi
  CUR=$mod; RESTORE=$file
  cp "$file" "$TMP/$mod.bak"
  # install mutant (exact-string replace; fails loudly if not found once)
  if ! python3 - "$file" "$old" "$new" <<'PY'
import sys
p, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(p, encoding="utf-8").read()
n = s.count(old)
if n != 1:
    sys.exit(f"marker appears {n} times (need 1): {old!r}")
open(p, "w", encoding="utf-8").write(s.replace(old, new, 1))
PY
  then
    cp "$TMP/$mod.bak" "$file"; echo "FAIL  $mod: marker not unique/found"; FAIL=$((FAIL+1)); continue
  fi
  cmake --build "$BUILD" --target "CrabsTK_${mod}_dbg" -j8 > "$TMP/${mod}.mbuild" 2>&1 || true
  md=$(mktemp -d "$TMP/run.XXXXXX")
  "$BUILD/CrabsTK_${mod}_dbg" "$md/f.bin" > "$TMP/${mod}.mrun" 2>&1; mrc=$?
  rm -rf "$md"
  cp "$TMP/$mod.bak" "$file"
  cmake --build "$BUILD" --target "CrabsTK_${mod}_dbg" -j8 > "$TMP/${mod}.rbuild" 2>&1 || true
  rd=$(mktemp -d "$TMP/run.XXXXXX")
  "$BUILD/CrabsTK_${mod}_dbg" "$rd/f.bin" > "$TMP/${mod}.rrun" 2>&1; rrc=$?
  rm -rf "$rd"
  okflag=$(grep -c '^PASS ' "$TMP/${mod}.rrun" 2>/dev/null || echo 0)
  if [ "$mrc" -ne 0 ] && [ "$rrc" -eq 0 ]; then
    echo "PASS  $mod: mutant exit=$mrc (caught) -> restored exit=0, $okflag PASS"; PASS=$((PASS+1))
  else
    echo "FAIL  $mod: mutant exit=$mrc (want !=0) / restored exit=$rrc (want 0)"; FAIL=$((FAIL+1))
  fi
done
echo "---- $PASS probed green, $FAIL failed ----"
[ "$FAIL" -eq 0 ]
