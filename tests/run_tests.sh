#!/usr/bin/env bash

set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$(mktemp -d "${TMPDIR:-/tmp}/cache-simulator-tests.XXXXXX")"
trap 'rm -rf "$build_dir"' EXIT

cxx="${CXX:-g++}"
"$cxx" -Wall -Wextra -std=c++11 -o "$build_dir/cache_sim" "$repo_dir/cache_sim.cpp"
"$cxx" -Wall -Wextra -std=c++11 -o "$build_dir/cache_sim_extra" "$repo_dir/cache_sim_extra.cpp"

assert_output() {
  local label="$1"
  local expected="$2"
  local actual
  actual="$(cat "$build_dir/cache_sim_output")"

  if [[ "$actual" != "$expected" ]]; then
    echo "FAILED: $label" >&2
    echo "Expected:" >&2
    printf '%s\n' "$expected" >&2
    echo "Actual:" >&2
    printf '%s\n' "$actual" >&2
    exit 1
  fi
}

printf '%s\n' '1 3 5 1 3 1' > "$build_dir/input"
(
  cd "$build_dir"
  ./cache_sim 4 2 input
)
assert_output "basic LRU behavior" $'1 : MISS\n3 : MISS\n5 : MISS\n1 : MISS\n3 : MISS\n1 : HIT'

printf '%s\n' '0 1 2 3 4 5 6 7' > "$build_dir/input"
(
  cd "$build_dir"
  ./cache_sim_extra 4 2 input 2
)
assert_output "multi-word blocks" $'0 : MISS (COMPULSORY)\n1 : HIT\n2 : MISS (COMPULSORY)\n3 : HIT\n4 : MISS (COMPULSORY)\n5 : HIT\n6 : MISS (COMPULSORY)\n7 : HIT'

printf '%s\n' '0 2 4 0 6 2' > "$build_dir/input"
(
  cd "$build_dir"
  ./cache_sim_extra 4 2 input 1
)
assert_output "shadow-cache LRU conflict classification" $'0 : MISS (COMPULSORY)\n2 : MISS (COMPULSORY)\n4 : MISS (COMPULSORY)\n0 : MISS (CONFLICT)\n6 : MISS (COMPULSORY)\n2 : MISS (CONFLICT)'

printf '%s\n' '2 6 10 2' > "$build_dir/input"
(
  cd "$build_dir"
  ./cache_sim_extra 4 2 input 2
)
assert_output "block-size conflict classification" $'2 : MISS (COMPULSORY)\n6 : MISS (COMPULSORY)\n10 : MISS (COMPULSORY)\n2 : MISS (CONFLICT)'

printf '%s\n' '1 2 3 4 5 6 7 8 9 1 2 3' > "$build_dir/input"
(
  cd "$build_dir"
  ./cache_sim_extra 4 2 input 1 8 2
)
assert_output "L1 and L2 behavior" $'1 : MISS (COMPULSORY)\n2 : MISS (COMPULSORY)\n3 : MISS (COMPULSORY)\n4 : MISS (COMPULSORY)\n5 : MISS (COMPULSORY)\n6 : MISS (COMPULSORY)\n7 : MISS (COMPULSORY)\n8 : MISS (COMPULSORY)\n9 : MISS (COMPULSORY)\n1 : MISS (CAPACITY)\n2 : HIT (L2)\n3 : HIT (L2)'

if "$build_dir/cache_sim" 4 0 "$build_dir/input" >/dev/null 2>&1; then
  echo "FAILED: zero associativity was accepted" >&2
  exit 1
fi

if "$build_dir/cache_sim" 3 1 "$build_dir/input" >/dev/null 2>&1; then
  echo "FAILED: non-power-of-two entry count was accepted" >&2
  exit 1
fi

if "$build_dir/cache_sim_extra" 4 2 "$build_dir/input" 3 >/dev/null 2>&1; then
  echo "FAILED: non-power-of-two block size was accepted" >&2
  exit 1
fi

if "$build_dir/cache_sim_extra" 4 2 "$build_dir/input" 1 8 >/dev/null 2>&1; then
  echo "FAILED: incomplete L2 configuration was accepted" >&2
  exit 1
fi

echo "All cache simulator tests passed."
