/*
 * ==================================================================
 * 코드명   : T08_B_Serial
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 8주(2)를 MQTT 대신 시리얼 모니터 입력으로 (오프라인판)
 * 구현 기능: 시리얼에 Color Picker 와 같은 문자열 "rgba(rrr, ggg, bbb, 1)" 입력 → 파싱 → RGB PWM 출력.
 *            "rgb(10, 20, 30)", "10,20,30", "10 20 30"(공백 구분)도 허용. 범위 밖 값은 0~255로 보정.
 * 장/주차  : 7장 아날로그 출력 / 과제 8주(2)
 * 출처     : survey/TASKS.md 8.png, original_code/CH07/CH07-06_RGB_RandomColor_lec.txt
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: rgba(255, 128, 0, 1) / rgba(0, 0, 255, 1) / 0,255,0 / 255 0 255
 * 예상 출력: > rgba(255, 128, 0, 1) → RGB : 255 128 0 (PWM 255 128 0)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, PWM_RANGE, COMMON_ANODE
 * 원본 대비: 과제 원문의 MQTT Color Picker → Serial 입력으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const int PWM_RANGE = 255;          // 255 또는 1023
const boolean COMMON_ANODE = false; // 애노드 공통이면 true
// ===== [수정 구간 끝] =====

int rValue, gValue, bValue;

// "rgba(rrr, ggg, bbb, 1)" / "r,g,b" / "r g b" → rValue/gValue/bValue
boolean parseRGBA(String s) {
  s.trim();
  int open = s.indexOf('(');
  int close = s.indexOf(')');
  String inner;
  if (open >= 0 && close > open) inner = s.substring(open + 1, close);
  else if (open < 0) inner = s;
  else return false;
  if (inner.indexOf(',') < 0) inner.replace(' ', ',');  // "255 0 255" → "255,0,255"

  int c1 = inner.indexOf(',');
  int c2 = inner.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;
  int c3 = inner.indexOf(',', c2 + 1);
  String rs = inner.substring(0, c1);
  String gs = inner.substring(c1 + 1, c2);
  String bs = (c3 > 0) ? inner.substring(c2 + 1, c3) : inner.substring(c2 + 1);
  rs.trim(); gs.trim(); bs.trim();
  if (rs.length() == 0 || gs.length() == 0 || bs.length() == 0) return false;
  rValue = constrain(rs.toInt(), 0, 255);
  gValue = constrain(gs.toInt(), 0, 255);
  bValue = constrain(bs.toInt(), 0, 255);
  return true;
}

// 0~255 값을 PWM 출력
void writeRGB(int r, int g, int b) {
  r = map(r, 0, 255, 0, PWM_RANGE);
  g = map(g, 0, 255, 0, PWM_RANGE);
  b = map(b, 0, 255, 0, PWM_RANGE);
  if (COMMON_ANODE) { r = PWM_RANGE - r; g = PWM_RANGE - g; b = PWM_RANGE - b; }
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
  Serial.println("(PWM " + String(r) + " " + String(g) + " " + String(b) + ")");
}

void setup() {
  Serial.begin(115200);
  analogWriteRange(PWM_RANGE);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  writeRGB(0, 0, 0);
  Serial.println("\n=== 과제 8주(2) 시리얼판: rgba(rrr, ggg, bbb, 1) 입력 ===");
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in.length() == 0) return;
    Serial.println("> " + in);
    if (parseRGBA(in)) {
      Serial.println("RGB : " + String(rValue) + " " + String(gValue) + " " + String(bValue));
      writeRGB(rValue, gValue, bValue);
    } else {
      Serial.println("형식 오류 — 예: rgba(255, 128, 0, 1)");
    }
  }
}
