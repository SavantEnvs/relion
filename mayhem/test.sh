#!/usr/bin/env bash
# mayhem/test.sh — runs relion's own catch2 unit test (tests/ctf.cpp: CTF::getCTF known answer) and
# mayhem's known-answer oracle over the readers the fuzzers target (STAR, MRC, PDB, splitString,
# symmetry). Both were built by mayhem/build.sh with normal flags. Counts are parsed from their
# output, so a program that exits 0 without output counts as failed.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

CATCH=build-test/relion_catch2_tests
ORACLE=build-test/relion_oracle
for b in "$CATCH" "$ORACLE"; do
  [ -x "$b" ] || { echo "missing $b — mayhem/build.sh did not build it" >&2; emit_ctrf "catch2+oracle" 0 1; exit 1; }
done

passed=0; failed=0
# catch2: one test case; success prints "All tests passed (N assertions in 1 test case)".
out=$("$CATCH" 2>&1); rc=$?
echo "$out"
if [ $rc -eq 0 ] && grep -q "All tests passed" <<<"$out"; then passed=$((passed+1)); else failed=$((failed+1)); fi

work=$(mktemp -d)
out=$("$ORACLE" "$work" 2>&1); rc=$?
echo "$out"
rm -rf "$work"
p=$(grep -c '^PASS ' <<<"$out"); f=$(grep -c '^FAIL ' <<<"$out")
expected=5
passed=$((passed+p)); failed=$((failed+f))
if [ $rc -ne 0 ] || [ $((p+f)) -ne $expected ]; then
  missing=$(( expected - p - f )); [ $missing -gt 0 ] || missing=1
  [ $rc -ne 0 ] && [ $f -gt 0 ] || failed=$((failed+missing))
fi
emit_ctrf "catch2+oracle" "$passed" "$failed"
