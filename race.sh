#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
g++ -std=c++20 -O2 -pthread CPP/task1/race.cpp -o race_cpp
cargo build -q --release --manifest-path Rust/Cargo.toml --bin race_rust --target-dir Rust/target
cp Rust/target/release/race_rust ./race_rust
temp=$(mktemp -d)
trap 'rm -rf -- "$temp"' EXIT
for lang in cpp rust; do
  for n in 1 4 8; do
    timeout 30 "./race_$lang" "$n" 256 > "$temp/log"
    test "$(grep -c 'ASCII OK' "$temp/log")" = 6
  done
  if "./race_$lang" 0 1 2>/dev/null; then exit 1; fi
  "./race_$lang" 4 40 Barrier --show | tail -n 4 | cut -c4- | sort > "$temp/$lang"
done
diff -u "$temp/cpp" "$temp/rust"
echo 'OK: 6 modes, 1/4/8 players, equal tracks'
if [[ ${1:-} == bench ]]; then
  dotnet build Benchmark/Race.csproj -c Release -o meter
  dotnet meter/Race.dll | tee stopwatch.txt
  dotnet meter/Race.dll bench | tee benchmark.log
  cp BenchmarkDotNet.Artifacts/results/Race-report.{csv,html} .
fi
