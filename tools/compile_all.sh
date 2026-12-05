#!/usr/bin/env bash
# exam_usb 아래 모든 Arduino 스케치를 ESP8266 NodeMCU(nodemcuv2)로 컴파일하고 결과를 기록한다.
# 사용: bash tools/compile_all.sh [대상폴더(기본 exam_usb)] [병렬수(기본 4)]
# 결과: tools/compile_results.tsv (상태<TAB>스케치경로<TAB>요약), 실패 로그: tools/compile_logs/
set -u
ROOT="/c/Users/USER/Internet"
CLI="/c/Users/USER/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe"
CFG="$ROOT/_toolchain/arduino-cli.yaml"
TARGET="${1:-$ROOT/exam_usb}"
JOBS="${2:-4}"
OUT="$ROOT/tools/compile_results.tsv"
LOGDIR="$ROOT/tools/compile_logs"
mkdir -p "$LOGDIR"
: > "$OUT.tmp"

compile_one() {
  local ino="$1"
  local dir; dir="$(dirname "$ino")"
  local name; name="$(basename "$dir")"
  local base; base="$(basename "$ino" .ino)"
  local rel="${dir#$ROOT/}"
  if [ "$name" != "$base" ]; then
    printf "NAME_MISMATCH\t%s\t폴더명과 ino 파일명 불일치\n" "$rel"
    return
  fi
  local log="$LOGDIR/$(echo "$rel" | tr '/' '_').log"
  local bp="$ROOT/_toolchain/build/$(echo "$rel" | md5sum | cut -c1-12)"
  # 병렬 빌드 시 오류 메시지 없이 exit 1 나는 일시 실패가 있어 1회 재시도
  if "$CLI" --config-file "$CFG" compile -b esp8266:esp8266:nodemcuv2 --build-path "$bp" "$dir" > "$log" 2>&1 \
     || { sleep 2; "$CLI" --config-file "$CFG" compile -b esp8266:esp8266:nodemcuv2 --build-path "$bp" "$dir" > "$log" 2>&1; }; then
    local flash; flash=$(grep -o 'used [0-9]* / 1048576' "$log" | head -1)
    printf "OK\t%s\t%s\n" "$rel" "$flash"
    rm -f "$log"
  else
    local err; err=$(grep -m1 -E 'error:|Error' "$log" | tr '\t' ' ' | cut -c1-200)
    printf "FAIL\t%s\t%s\n" "$rel" "$err"
  fi
}
export -f compile_one
export ROOT CLI CFG LOGDIR

find "$TARGET" -name '*.ino' -not -path '*/_toolchain/*' -not -path '*/original_code/*' | sort > "$ROOT/tools/.ino_list"
TOTAL=$(wc -l < "$ROOT/tools/.ino_list")
echo "대상 스케치: $TOTAL 개 (병렬 $JOBS)"
tr '\n' '\0' < "$ROOT/tools/.ino_list" | xargs -0 -P "$JOBS" -I{} bash -c 'compile_one "$@"' _ {} >> "$OUT.tmp"
sort -k2 "$OUT.tmp" > "$OUT"; rm -f "$OUT.tmp"
echo "OK:   $(grep -c '^OK' "$OUT")"
echo "FAIL: $(grep -c '^FAIL' "$OUT")"
echo "NAME_MISMATCH: $(grep -c '^NAME_MISMATCH' "$OUT")"
grep -v '^OK' "$OUT" || true
