#!/usr/bin/env bash
# Usage: ./run_tests.sh path/to/ISAProject [extra VM flags...]
# Runs every tN_*.elf in this folder and compares output + exit code
# against tN_*.expected (exit code 0 unless named in EXIT_CODES below).
VM="$1"; shift
declare -A EXIT_CODES=( [t01_putchar_exit]=7 )
pass=0; fail=0
for elf in t*_*.elf; do
  name="${elf%.elf}"
  want_out="$(cat "$name.expected")"
  want_code="${EXIT_CODES[$name]:-0}"
  got_out="$(timeout 20 "$VM" -i "$elf" -harts 1 "$@" 2>/dev/null)"; got_code=$?
  if [[ "$got_out" == "$want_out" && "$got_code" == "$want_code" ]]; then
    echo "PASS  $name"; ((pass++))
  else
    [[ $got_code == 124 ]] && note=" (timed out)" || note=""
    echo "FAIL  $name   expected '$want_out' exit $want_code, got '$got_out' exit $got_code$note"; ((fail++))
  fi
done
echo "$pass passed, $fail failed"
