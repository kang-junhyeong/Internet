#!/bin/bash
# 06 폴더의 모든 스케치 + _build/variants 컴파일. 결과: _build/compile_result.txt
CLI="/c/Users/USER/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe"
CFG="/c/Users/USER/Internet/_toolchain/arduino-cli.yaml"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$HERE/_build/compile_result.txt"
LOGD="$HERE/_build/logs"
mkdir -p "$LOGD"; : > "$OUT"
FILTER="$1"
for d in "$HERE"/TPL_* "$HERE"/_build/variants/V_*; do
  [ -d "$d" ] || continue
  n=$(basename "$d")
  if [ -n "$FILTER" ] && [[ "$n" != *$FILTER* ]]; then continue; fi
  if "$CLI" --config-file "$CFG" compile -b esp8266:esp8266:nodemcuv2 "$d" > "$LOGD/$n.log" 2>&1; then
    sz=$(grep -o "Sketch uses [0-9]* bytes" "$LOGD/$n.log" | head -1)
    [ -z "$sz" ] && sz=$(grep -io "IROM.*" "$LOGD/$n.log" | head -1)
    echo "OK   $n  $sz" | tee -a "$OUT"
  else
    echo "FAIL $n" | tee -a "$OUT"
  fi
done
