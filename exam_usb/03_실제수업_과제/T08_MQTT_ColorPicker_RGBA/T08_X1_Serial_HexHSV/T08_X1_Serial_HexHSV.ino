/*
 * ==================================================================
 * 코드명   : T08_X1_Serial_HexHSV
 * 분류     : [자체] 과제 8주(2) 응용 — 색 입력 형식 확장 (HEX "#FF00AA", HSV, 색 이름, rgba)
 * 구현 기능: 시리얼 입력 형식을 자동 판별해 RGB PWM 출력
 *              #FF00AA 또는 FF00AA      → HEX (Color Picker HEX 포맷)
 *              hsv(300, 100, 100)        → H 0~360, S 0~100, V 0~100
 *              rgba(255, 0, 170, 1) / rgb(255, 0, 170) / 255,0,170
 *              red / green / blue / yellow / cyan / magenta / white / orange / purple / off
 *            결과를 "RGB : r g b  HEX #RRGGBB" 로 출력.
 * 장/주차  : 7장 PWM / 과제 8주(2) 응용
 * 출처     : survey/TASKS.md 8.png (자체 확장)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: #FF00AA / hsv(120, 100, 50) / orange / rgba(10, 20, 30, 1)
 * 예상 출력: > #FF00AA → RGB : 255 0 170  HEX #FF00AA
 *            > hsv(120, 100, 50) → RGB : 0 127 0  HEX #007F00
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, PWM_RANGE, COMMON_ANODE
 * 원본 대비: 자체 응용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const int PWM_RANGE = 255;
const boolean COMMON_ANODE = false;
// ===== [수정 구간 끝] =====

int rValue, gValue, bValue;

// 16진수 문자 1개 → 0~15 (아니면 -1)
int hexDigit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// "FF00AA" (6글자) → rValue/gValue/bValue
boolean parseHex(String h) {
  if (h.length() != 6) return false;
  int v[6];
  for (int i = 0; i < 6; i++) { v[i] = hexDigit(h.charAt(i)); if (v[i] < 0) return false; }
  rValue = v[0] * 16 + v[1];
  gValue = v[2] * 16 + v[3];
  bValue = v[4] * 16 + v[5];
  return true;
}

// 괄호 안 / 콤마 구분 숫자 3개 → n1, n2, n3 전역에 저장
float n1, n2, n3;
boolean parse3(String s) {
  int open = s.indexOf('(');
  int close = s.indexOf(')');
  String inner = (open >= 0 && close > open) ? s.substring(open + 1, close) : s;
  int c1 = inner.indexOf(',');
  int c2 = inner.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;
  int c3 = inner.indexOf(',', c2 + 1);
  n1 = inner.substring(0, c1).toFloat();
  n2 = inner.substring(c1 + 1, c2).toFloat();
  n3 = ((c3 > 0) ? inner.substring(c2 + 1, c3) : inner.substring(c2 + 1)).toFloat();
  return true;
}

// HSV(H 0~360, S 0~100, V 0~100) → RGB 0~255
void hsvToRgb(float h, float s, float v) {
  h = constrain(h, 0, 360); s = constrain(s, 0, 100) / 100.0; v = constrain(v, 0, 100) / 100.0;
  float c = v * s;                              // 채도 성분
  float hh = h / 60.0;
  float x = c * (1 - fabs(fmod(hh, 2) - 1));
  float r1 = 0, g1 = 0, b1 = 0;
  if (hh < 1)      { r1 = c; g1 = x; }
  else if (hh < 2) { r1 = x; g1 = c; }
  else if (hh < 3) { g1 = c; b1 = x; }
  else if (hh < 4) { g1 = x; b1 = c; }
  else if (hh < 5) { r1 = x; b1 = c; }
  else             { r1 = c; b1 = x; }
  float m = v - c;
  rValue = (int)((r1 + m) * 255); gValue = (int)((g1 + m) * 255); bValue = (int)((b1 + m) * 255);
}

// 색 이름 → RGB
boolean parseName(String n) {
  n.toLowerCase();
  if (n == "red")          { rValue = 255; gValue = 0;   bValue = 0; }
  else if (n == "green")   { rValue = 0;   gValue = 255; bValue = 0; }
  else if (n == "blue")    { rValue = 0;   gValue = 0;   bValue = 255; }
  else if (n == "yellow")  { rValue = 255; gValue = 255; bValue = 0; }
  else if (n == "cyan")    { rValue = 0;   gValue = 255; bValue = 255; }
  else if (n == "magenta") { rValue = 255; gValue = 0;   bValue = 255; }
  else if (n == "white")   { rValue = 255; gValue = 255; bValue = 255; }
  else if (n == "orange")  { rValue = 255; gValue = 100; bValue = 0; }
  else if (n == "purple")  { rValue = 128; gValue = 0;   bValue = 128; }
  else if (n == "off")     { rValue = 0;   gValue = 0;   bValue = 0; }
  else return false;
  return true;
}

// 0~255 값을 PWM 출력
void writeRGB(int r, int g, int b) {
  r = map(constrain(r, 0, 255), 0, 255, 0, PWM_RANGE);
  g = map(constrain(g, 0, 255), 0, 255, 0, PWM_RANGE);
  b = map(constrain(b, 0, 255), 0, 255, 0, PWM_RANGE);
  if (COMMON_ANODE) { r = PWM_RANGE - r; g = PWM_RANGE - g; b = PWM_RANGE - b; }
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
}

// 2자리 HEX 문자열
String hex2(int v) {
  String s = String(v, HEX);
  s.toUpperCase();
  return (v < 16) ? "0" + s : s;
}

// ===== [시험 수정 구간: 명령 처리] =====
boolean parseAny(String in) {
  String low = in; low.toLowerCase();
  if (in.startsWith("#")) return parseHex(in.substring(1));
  if (low.startsWith("hsv")) { if (!parse3(in)) return false; hsvToRgb(n1, n2, n3); return true; }
  if (low.startsWith("rgb") || in.indexOf(',') > 0) {
    if (!parse3(in)) return false;
    rValue = constrain((int)n1, 0, 255); gValue = constrain((int)n2, 0, 255); bValue = constrain((int)n3, 0, 255);
    return true;
  }
  if (parseHex(in)) return true;   // # 없는 6자리 HEX
  return parseName(in);
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(PWM_RANGE);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  writeRGB(0, 0, 0);
  Serial.println("\n입력: #FF00AA / hsv(300, 100, 100) / rgba(255, 0, 170, 1) / red ...");
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in.length() == 0) return;
    Serial.println("> " + in);
    if (parseAny(in)) {
      writeRGB(rValue, gValue, bValue);
      Serial.println("RGB : " + String(rValue) + " " + String(gValue) + " " + String(bValue) +
                     "  HEX #" + hex2(rValue) + hex2(gValue) + hex2(bValue));
    } else {
      Serial.println("형식 오류");
    }
  }
}
