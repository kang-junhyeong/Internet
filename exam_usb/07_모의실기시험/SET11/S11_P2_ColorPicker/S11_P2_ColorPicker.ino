/*
 * ==================================================================
 * 코드명   : S11_P2_ColorPicker
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET11 문제2 [과제 변형] (과제 8주(2) Color Picker, MQTT → 시리얼)
 * 구현 기능: 시리얼로 Color Picker 형식 "rgba(255, 128, 0, 1)" 입력 → R,G,B(0~255) 파싱 → RGB LED PWM 출력
 *            추가 형식: "rgb(255,128,0)", "#FF8000"(16진수), "OFF"
 *            0~255 → PWM 0~1023 변환(analogWriteRange(1023)), 형식/범위 오류 메시지
 * 장/주차  : 7장 아날로그 출력(PWM) / 과제 8주(2) (task/8.png)
 * 출처     : survey/TASKS.md 8.png 전사 (전송 포맷 rgba(rrr, ggg, bbb, 1), 각 0~255, ggg·bbb 앞 공백 1개),
 *            교재 7장 analogWrite / RGB LED (캐소드 공통 R=D1 G=D2 B=D3)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), 공통(긴 다리)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: rgba(255, 128, 0, 1)  /  rgb(0,0,255)  /  #00FF80  /  OFF  /  rgba(300, 0, 0, 1)
 * 예상 출력:
 *   > rgba(255, 128, 0, 1)
 *   R=255 G=128 B=0 → PWM(1023, 514, 0)
 *   > rgba(300, 0, 0, 1) → 범위 오류: 각 값 0~255
 *   > hello → 형식 오류: rgba(r, g, b, a) / rgb(r, g, b) / #RRGGBB / OFF
 * 인터넷   : 불필요 (원 과제의 MQTT Color Picker → 시리얼 입력으로 대체)
 * 수정할 곳: [시험 수정 구간] 검색 → RGB 핀, COMMON_ANODE, PWM 범위
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define RED_PIN   D1         // GPIO5
#define GREEN_PIN D2         // GPIO4
#define BLUE_PIN  D3         // GPIO0
#define COMMON_ANODE false   // 애노드 공통이면 true (값 반전)
#define PWM_MAX   1023       // analogWriteRange 값
// ===== [수정 구간 끝] =====

int colorR = 0, colorG = 0, colorB = 0;   // 파싱 결과 (0~255)
String parseError = "";                   // "" 정상 / "FORMAT" / "RANGE"

// 앞뒤 공백 제거 후 0 이상 정수인지 검사, 맞으면 값, 아니면 -1
int toColorValue(String s) {
  s.trim();
  if (s.length() == 0) return -1;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return -1;
  }
  return s.toInt();
}

// "255, 128, 0, 1" 또는 "255,128,0" → colorR/G/B. need = 3(rgb) 또는 4(rgba)
bool parseList(String body, int need) {
  String part[4];
  int n = 0, start = 0;
  for (int i = 0; i <= (int)body.length(); i++) {
    if (i == (int)body.length() || body.charAt(i) == ',') {
      if (n >= 4) { parseError = "FORMAT"; return false; }   // 항목이 너무 많음
      part[n++] = body.substring(start, i);
      start = i + 1;
    }
  }
  if (n != need) { parseError = "FORMAT"; return false; }
  int v[3];
  for (int k = 0; k < 3; k++) {
    v[k] = toColorValue(part[k]);
    if (v[k] < 0) { parseError = "FORMAT"; return false; }
    if (v[k] > 255) { parseError = "RANGE"; return false; }
  }
  colorR = v[0]; colorG = v[1]; colorB = v[2];               // 알파(4번째)는 무시
  return true;
}

// 16진수 두 글자 → 0~255, 잘못되면 -1
int hexByte(String s) {
  int v = 0;
  for (int i = 0; i < 2; i++) {
    char c = s.charAt(i);
    int d;
    if (c >= '0' && c <= '9') d = c - '0';
    else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
    else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
    else return -1;
    v = v * 16 + d;
  }
  return v;
}

// 입력 문자열 해석 → colorR/G/B 설정. 성공 true
bool parseColor(String in) {
  parseError = "";
  String low = in;
  low.toLowerCase();
  if (low == "off") { colorR = colorG = colorB = 0; return true; }
  if (low.startsWith("rgba(") && low.endsWith(")")) return parseList(in.substring(5, in.length() - 1), 4);
  if (low.startsWith("rgb(") && low.endsWith(")"))  return parseList(in.substring(4, in.length() - 1), 3);
  if (in.length() == 7 && in.charAt(0) == '#') {
    int r = hexByte(in.substring(1, 3));
    int g = hexByte(in.substring(3, 5));
    int b = hexByte(in.substring(5, 7));
    if (r < 0 || g < 0 || b < 0) { parseError = "FORMAT"; return false; }
    colorR = r; colorG = g; colorB = b;
    return true;
  }
  parseError = "FORMAT";
  return false;
}

// RGB LED PWM 출력 (0~255 → 0~PWM_MAX)
void RGBLED_PWM(int r, int g, int b) {
  int pr = map(r, 0, 255, 0, PWM_MAX);
  int pg = map(g, 0, 255, 0, PWM_MAX);
  int pb = map(b, 0, 255, 0, PWM_MAX);
  if (COMMON_ANODE) { pr = PWM_MAX - pr; pg = PWM_MAX - pg; pb = PWM_MAX - pb; }
  analogWrite(RED_PIN, pr);
  analogWrite(GREEN_PIN, pg);
  analogWrite(BLUE_PIN, pb);
  Serial.println("R=" + String(r) + " G=" + String(g) + " B=" + String(b) +
                 " → PWM(" + String(map(r, 0, 255, 0, PWM_MAX)) + ", " + String(map(g, 0, 255, 0, PWM_MAX)) +
                 ", " + String(map(b, 0, 255, 0, PWM_MAX)) + ")");
}

void setup() {
  Serial.begin(115200);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  analogWriteRange(PWM_MAX);       // PWM 범위 0~1023 (코어 3.x 기본 255 → 통일)
  RGBLED_PWM(0, 0, 0);
  Serial.println();
  Serial.println("색 입력: rgba(255, 128, 0, 1) / rgb(0,0,255) / #00FF80 / OFF");
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in.length() == 0) return;
    Serial.println("> " + in);
    if (parseColor(in)) {
      RGBLED_PWM(colorR, colorG, colorB);
    } else if (parseError == "RANGE") {
      Serial.println("범위 오류: 각 값 0~255");
    } else {
      Serial.println("형식 오류: rgba(r, g, b, a) / rgb(r, g, b) / #RRGGBB / OFF");
    }
  }
}
