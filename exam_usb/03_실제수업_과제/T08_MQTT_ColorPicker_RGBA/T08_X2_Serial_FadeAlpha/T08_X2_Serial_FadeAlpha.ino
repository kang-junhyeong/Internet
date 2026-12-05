/*
 * ==================================================================
 * 코드명   : T08_X2_Serial_FadeAlpha
 * 분류     : [자체] 과제 8주(2) 응용 — rgba 의 알파값을 밝기로 사용 + 새 색으로 부드럽게 전환 (1023 해상도)
 * 구현 기능: "rgba(rrr, ggg, bbb, a)" 입력 → a(0.0~1.0)를 밝기 배율로 적용하고 0~255 → 0~1023 으로 map 한 뒤
 *            FADE_MS 동안 현재 색에서 새 색으로 선형 전환 (millis, delay 없음).
 *            fade 0 / fade 1000 으로 전환 시간 변경 가능.
 * 장/주차  : 7장 PWM / 과제 8주(2) 응용
 * 출처     : survey/TASKS.md 8.png, original_code/CH07/CH07-05_MQTT_PWM_LED_lec.txt(analogWriteRange(1023))
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: rgba(255, 0, 0, 1) / rgba(255, 0, 0, 0.3) / fade 2000
 * 예상 출력: > rgba(255, 0, 0, 0.3) → 목표 PWM(0~1023) : 306 0 0  (알파 0.30, 전환 500ms)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, FADE_MS 기본값, FADE_STEP_MS
 * 원본 대비: 자체 응용 (원 과제는 알파 무시 — 여기선 활용)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
unsigned long FADE_MS = 500;           // 전환 시간(ms) — "fade N" 으로 변경 가능
const unsigned long FADE_STEP_MS = 10; // 전환 갱신 간격(ms)
// ===== [수정 구간 끝] =====

int curPWM[3] = {0, 0, 0};     // 현재 출력값 (0~1023)
int startPWM[3] = {0, 0, 0};   // 전환 시작값
int targetPWM[3] = {0, 0, 0};  // 목표값
unsigned long fadeStart = 0;
boolean fading = false;
unsigned long lastStep = 0;

// rgba 파싱 → targetPWM 설정 (알파 없으면 1.0)
boolean parseRGBA(String s) {
  int open = s.indexOf('(');
  int close = s.indexOf(')');
  String inner = (open >= 0 && close > open) ? s.substring(open + 1, close) : s;
  int c1 = inner.indexOf(',');
  int c2 = inner.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return false;
  int c3 = inner.indexOf(',', c2 + 1);
  int r = constrain(inner.substring(0, c1).toInt(), 0, 255);
  int g = constrain(inner.substring(c1 + 1, c2).toInt(), 0, 255);
  int b = constrain(((c3 > 0) ? inner.substring(c2 + 1, c3) : inner.substring(c2 + 1)).toInt(), 0, 255);
  float a = 1.0;
  if (c3 > 0) { String as = inner.substring(c3 + 1); as.trim(); if (as.length() > 0) a = constrain(as.toFloat(), 0.0, 1.0); }
  targetPWM[0] = (int)(map(r, 0, 255, 0, 1023) * a);
  targetPWM[1] = (int)(map(g, 0, 255, 0, 1023) * a);
  targetPWM[2] = (int)(map(b, 0, 255, 0, 1023) * a);
  Serial.println("목표 PWM(0~1023) : " + String(targetPWM[0]) + " " + String(targetPWM[1]) + " " + String(targetPWM[2]) +
                 "  (알파 " + String(a) + ", 전환 " + String(FADE_MS) + "ms)");
  return true;
}

// 현재 값 출력
void writePWM() {
  analogWrite(rLedPin, curPWM[0]);
  analogWrite(gLedPin, curPWM[1]);
  analogWrite(bLedPin, curPWM[2]);
}

void setup() {
  Serial.begin(115200);
  analogWriteRange(1023); // 10비트
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  writePWM();
  Serial.println("\nrgba(r, g, b, a) 입력 (a=0~1 밝기) / fade <ms>");
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    if (in.length() > 0) {
      Serial.println("> " + in);
      if (in.startsWith("fade ")) { FADE_MS = in.substring(5).toInt(); Serial.println("전환 시간 = " + String(FADE_MS) + "ms"); }
      else if (parseRGBA(in)) {
        for (int i = 0; i < 3; i++) startPWM[i] = curPWM[i];
        fadeStart = millis();
        fading = true;
      }
      else Serial.println("형식 오류 — 예: rgba(255, 128, 0, 0.5)");
    }
  }

  if (fading && millis() - lastStep >= FADE_STEP_MS) {
    lastStep = millis();
    unsigned long el = millis() - fadeStart;
    if (FADE_MS == 0 || el >= FADE_MS) {          // 전환 끝
      for (int i = 0; i < 3; i++) curPWM[i] = targetPWM[i];
      fading = false;
      writePWM();
      Serial.println("전환 완료");
    } else {
      for (int i = 0; i < 3; i++) curPWM[i] = startPWM[i] + (long)(targetPWM[i] - startPWM[i]) * el / FADE_MS;
      writePWM();
    }
  }
}
