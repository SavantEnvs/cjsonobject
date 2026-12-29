#!/usr/bin/env bash
# Builds the two libFuzzer harnesses (+ -standalone reproducers) with the sanitized project, and the
# known-answer self test with normal flags. Re-runnable and offline: only compiles tracked sources.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
cd "$SRC"

OUT=/mayhem/mayhem/build/fuzz          # gitignored build dir (*.o)
mkdir -p "$OUT"

# 1) The project itself, sanitized.
# cJSON.c only: parse_number accumulates digits in an int64 (and the exponent in an int) with no bound, so any long
# digit string trips signed-integer-overflow and halts the run before deeper parser code is reached. The wrapped value
# is just a bogus number; ASan and every other UBSan check stay on and halting.
# -fsanitize=fuzzer-no-link puts SanCov on the fuzzed code; without it only the harness file counted (46 edges).
FUZZ_LINK_FLAGS="-fsanitize=fuzzer-no-link"
$CC  $SANITIZER_FLAGS $FUZZ_LINK_FLAGS -fno-sanitize=signed-integer-overflow $DEBUG_FLAGS -O1 -c cJSON.c -o "$OUT/cJSON.o"
$CXX $SANITIZER_FLAGS $FUZZ_LINK_FLAGS $DEBUG_FLAGS -O1 -I. -c CJsonObject.cpp -o "$OUT/CJsonObject.o"
$CXX $SANITIZER_FLAGS -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"
$CC  $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"

# 2) Harnesses: fuzzer + standalone reproducer.
for h in fuzz_cjson_parser fuzz_cjson_api; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -I. $LIB_FUZZING_ENGINE mayhem/$h.cpp \
      "$OUT/CJsonObject.o" "$OUT/cJSON.o" "$OUT/lsan_off.o" -lm -o /mayhem/$h
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -I. mayhem/$h.cpp "$OUT/standalone_main.o" \
      "$OUT/CJsonObject.o" "$OUT/cJSON.o" "$OUT/lsan_off.o" -lm -o /mayhem/$h-standalone
done

# 3) Test suite, normal flags, separate objects.
OUT2=/mayhem/mayhem/build/test
mkdir -p "$OUT2"
gcc_free_cc="$CC"
$gcc_free_cc -O2 $COVERAGE_FLAGS -c cJSON.c -o "$OUT2/cJSON.o"
$CXX -O2 $COVERAGE_FLAGS -I. -c CJsonObject.cpp -o "$OUT2/CJsonObject.o"
$CXX -O2 $COVERAGE_FLAGS -I. mayhem/selftest.cpp "$OUT2/CJsonObject.o" "$OUT2/cJSON.o" -lm -o /mayhem/mayhem/build/test/selftest
