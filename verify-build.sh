#!/bin/bash
# Builds Gonga in Release, renders the scenes in tests/smoke and compares each
# render with its expected image. Rendering is deterministic, so a match means
# byte-identical. Exits non-zero if any check fails.
#   ./verify-build.sh
#   CMAKE=/path/to/cmake QT_DIR=/path/to/Qt/6.x/macos ./verify-build.sh
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1

CMAKE="${CMAKE:-$HOME/Qt/Tools/CMake/CMake.app/Contents/bin/cmake}"
QT_DIR="${QT_DIR:-$HOME/Qt/6.9.3/macos}"
OUT=build/smoke
FAILED=0

pass() { echo "PASS  $1"; }
fail() { echo "FAIL  $1"; FAILED=$((FAILED + 1)); }
finish() {
  if [ "$FAILED" -eq 0 ]; then echo "RESULT: PASS (all checks passed)"; exit 0; fi
  echo "RESULT: FAIL ($FAILED check(s) failed)"; exit 1
}

# Runs one build step. On failure, shows the end of its log and stops.
step() {
  local name="$1" log="$OUT/$1.log"; shift
  if "$@" >"$log" 2>&1; then pass "$name"; else tail -n 30 "$log"; fail "$name (log: $log)"; finish; fi
}

mkdir -p "$OUT" || exit 1
step configure "$CMAKE" -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_DIR"
step build "$CMAKE" --build build -j8

for name in 40_dof_off_reference 07_density_remap_noise; do
  # Remove the old render first: the renderer exits 0 even if it cannot save.
  rm -f "$OUT/$name.png"
  if ! ./build/projects_ray "tests/smoke/$name.ini" >"$OUT/$name.log" 2>&1 || [ ! -s "$OUT/$name.png" ]; then
    fail "render $name (log: $OUT/$name.log)"
    continue
  fi
  pass "render $name"
  if cmp -s "$OUT/$name.png" "tests/smoke/$name.expected.png"; then
    pass "compare $name (byte-identical)"
  else
    fail "compare $name ($OUT/$name.png differs from tests/smoke/$name.expected.png)"
  fi
done
finish
