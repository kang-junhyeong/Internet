/*
 * ==================================================================
 * 코드명   : T13_X_DHT22_Diagnostic
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 13주 보조: DHT22 이상값(예: 140.7°C, 습도 54.0%) 원인 점검용 진단 스케치
 * 구현 기능: 2.5초마다 아래 4가지를 돌아가며 실행해 시리얼에 출력 (한 번 읽은 뒤 최소 2초 간격 유지)
 *            ① RAW 읽기(시작 신호 1.1ms = DHT22 방식) → 5바이트 원본(HEX), 체크섬, DHT22 해석 / DHT11 해석 동시 출력
 *            ② RAW 읽기(시작 신호 20ms = DHT11 방식) → 같은 출력 (어느 시작 신호에 응답하는지로 센서 종류 추정)
 *            ③ Adafruit 라이브러리 DHT22 로 읽은 값 (readTemperature(false)=섭씨, readTemperature(true)=화씨, readHumidity)
 *            ④ Adafruit 라이브러리 DHT11 로 읽은 값
 *            시작 시 데이터선 대기 레벨 확인 (HIGH 여야 정상 — LOW 면 풀업 없음/배선 오류)
 *            시리얼 "p3"/"p4"/"p0"/"p7" 등 입력 → 진단 핀을 D3/D4/D0/D7 로 바꿔 다시 시험 (다른 핀 시험)
 * 장/주차  : 6장 아날로그 입력(DHT22) / 과제 13주(1) 보조
 * 출처     : 자체 작성. 데이터 형식: DHT22 = 습도·온도 각 16비트(0.1 단위, 온도 최상위 비트=부호), DHT11 = 정수 바이트 + 소수 바이트,
 *            5번째 바이트 = 앞 4바이트 합의 하위 8비트(체크섬). 해석식은 Adafruit DHT 라이브러리와 동일.
 * 준비 부품: NodeMCU 1, DHT22(또는 의심되는 센서) 1, 10KΩ 1(모듈형이 아닌 4핀 센서일 때 DATA-3.3V 풀업)
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT VCC-3.3V, GND-GND, DATA-D3(GPIO0) (T13_01 과 같은 핀. 시리얼 p 명령으로 변경 가능)
 *            4핀 센서: 1번 VCC, 2번 DATA, 3번 NC, 4번 GND (정면 그물망 기준 왼쪽부터)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (없음, 자동 반복) / p4 → D4 로 핀 변경
 * 예상 출력(정상 DHT22, 26.3°C, 54.0%):
 *   [RAW 1.1ms] 02 1C 01 07 26  체크섬 OK
 *      DHT22 해석: 습도 54.0 %, 온도 26.3 C   ← 정상이면 이쪽이 맞는 값
 *      DHT11 해석: 습도 4.8 %, 온도 1.7 C
 *   [LIB DHT22] T=26.30 C (화씨 79.34 F), H=54.00 %
 *   [LIB DHT11] T=1.70 C, H=4.80 %   ← DHT22 를 DHT11 로 설정하면 이런 엉뚱한 값
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DIAG_PIN, INTERVAL
 * 원본 대비: 해당 없음(자체 작성). RAW 읽기는 noInterrupts() 상태로 약 5ms 동안 비트 폭을 micros() 로 측정.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <DHT.h>   // Adafruit DHT 라이브러리 (③④ 비교용)

// ===== [시험 수정 구간] =====
int DIAG_PIN = D3;                       // 진단할 DHT DATA 핀 (T13_01 과 같은 D3)
const unsigned long INTERVAL = 2500;     // 단계 간격(ms) — DHT22 는 2초 이상 간격 필요
// ===== [수정 구간 끝] =====

DHT *dht22 = NULL;    // 라이브러리 DHT22 객체 (핀 변경 시 다시 만듦)
DHT *dht11 = NULL;    // 라이브러리 DHT11 객체
byte raw[5];          // RAW 5바이트
String rawError = ""; // RAW 실패 이유
int step = 0;         // 0 RAW1.1ms, 1 RAW20ms, 2 LIB22, 3 LIB11
unsigned long lastTime = 0;

// 핀 레벨이 level 인 동안의 시간(µs). 1000µs 넘으면 -1 (타임아웃)
long expectPulse(int level) {
  unsigned long t0 = micros();
  while (digitalRead(DIAG_PIN) == level) {
    if (micros() - t0 > 1000) return -1;
  }
  return (long)(micros() - t0);
}

// RAW 읽기: startLowUs 동안 LOW 시작 신호 → 응답 → 40비트. 성공 true
bool readRaw(unsigned long startLowUs) {
  long cycles[80];
  for (int i = 0; i < 5; i++) raw[i] = 0;
  pinMode(DIAG_PIN, INPUT_PULLUP);
  delay(1);
  pinMode(DIAG_PIN, OUTPUT);              // 시작 신호: LOW 유지
  digitalWrite(DIAG_PIN, LOW);
  if (startLowUs >= 10000) delay(startLowUs / 1000);
  else delayMicroseconds(startLowUs);

  noInterrupts();                         // 비트 폭 측정 중 인터럽트 금지 (약 5ms)
  pinMode(DIAG_PIN, INPUT_PULLUP);        // 선 놓기 → 센서가 응답
  delayMicroseconds(55);
  long a = expectPulse(LOW);              // 센서 응답 LOW 80µs
  long b = expectPulse(HIGH);             // 센서 응답 HIGH 80µs
  if (a < 0 || b < 0) {
    interrupts();
    rawError = "센서 응답 없음 (배선/전원/풀업/핀/시작신호 길이)";
    return false;
  }
  for (int i = 0; i < 80; i += 2) {
    cycles[i] = expectPulse(LOW);         // 각 비트 앞 LOW 50µs
    cycles[i + 1] = expectPulse(HIGH);    // HIGH 26~28µs = 0, 70µs = 1
  }
  interrupts();

  for (int i = 0; i < 40; i++) {
    long low = cycles[2 * i], high = cycles[2 * i + 1];
    if (low < 0 || high < 0) { rawError = "비트 " + String(i) + " 에서 타임아웃 (접촉 불량/노이즈)"; return false; }
    raw[i / 8] <<= 1;
    if (high > low) raw[i / 8] |= 1;      // HIGH 가 LOW 보다 길면 1
  }
  return true;
}

// 2자리 HEX
String hex2(byte v) {
  String s = String(v, HEX);
  s.toUpperCase();
  return (v < 0x10 ? "0" : "") + s;
}

// RAW 결과 출력 (DHT22 해석 / DHT11 해석)
void printRaw(String title) {
  Serial.print(title + " ");
  for (int i = 0; i < 5; i++) Serial.print(hex2(raw[i]) + " ");
  byte sum = raw[0] + raw[1] + raw[2] + raw[3];
  Serial.println(sum == raw[4] ? " 체크섬 OK" : " 체크섬 불일치 (계산 " + hex2(sum) + ") → 배선/노이즈/전원 의심");

  float h22 = ((raw[0] << 8) | raw[1]) * 0.1;
  float t22 = (((raw[2] & 0x7F) << 8) | raw[3]) * 0.1;
  if (raw[2] & 0x80) t22 = -t22;
  Serial.println("   DHT22 해석: 습도 " + String(h22, 1) + " %, 온도 " + String(t22, 1) + " C");

  float h11 = raw[0] + raw[1] * 0.1;
  float t11 = raw[2];
  if (raw[3] & 0x80) t11 = -1 - t11;
  t11 += (raw[3] & 0x0F) * 0.1;
  Serial.println("   DHT11 해석: 습도 " + String(h11, 1) + " %, 온도 " + String(t11, 1) + " C");
  if (h22 > 100 || t22 > 80 || t22 < -40) Serial.println("   ※ DHT22 해석이 범위 밖 → DHT11 센서이거나 비트 오류");
}

// 라이브러리 객체를 현재 핀으로 (다시) 만들기
void makeLibObjects() {
  if (dht22) delete dht22;
  if (dht11) delete dht11;
  dht22 = new DHT(DIAG_PIN, DHT22);
  dht11 = new DHT(DIAG_PIN, DHT11);
  dht22->begin();
  dht11->begin();
}

// 데이터선 대기 레벨 확인
void checkIdle() {
  pinMode(DIAG_PIN, INPUT);
  delay(5);
  int lv = digitalRead(DIAG_PIN);
  Serial.println("[핀 GPIO" + String(DIAG_PIN) + "] 대기 레벨 = " + String(lv == HIGH ? "HIGH (정상)" : "LOW → 풀업 저항 없음/배선 오류/센서 고장"));
  if (DIAG_PIN == 16) Serial.println("   ※ D0(GPIO16)은 DHT 사용 불가 (코어가 INPUT_PULLUP 무시) → D4/D7 등으로 옮길 것");
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("=== DHT 진단 시작 === (p0/p3/p4/p5/p6/p7 입력 시 진단 핀 변경)");
  checkIdle();
  makeLibObjects();
  lastTime = millis();
}

void loop() {
  // 핀 변경 명령: p3 → D3 ...
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 2 && (cmd[0] == 'p' || cmd[0] == 'P')) {
      int dNum = cmd[1] - '0';
      const int dPin[9] = {D0, D1, D2, D3, D4, D5, D6, D7, D8};
      if (dNum >= 0 && dNum <= 8) {
        DIAG_PIN = dPin[dNum];
        Serial.println("진단 핀 → D" + String(dNum) + " (GPIO" + String(DIAG_PIN) + ")");
        checkIdle();
        makeLibObjects();
        step = 0;
        lastTime = millis();
      }
    }
  }

  if (millis() - lastTime < INTERVAL) return;
  lastTime = millis();

  if (step == 0) {
    if (readRaw(1100)) printRaw("[RAW 1.1ms]");
    else Serial.println("[RAW 1.1ms] 실패: " + rawError + "  (DHT11 은 1.1ms 시작신호에 응답 안 할 수 있음)");
  } else if (step == 1) {
    if (readRaw(20000)) printRaw("[RAW 20ms ]");
    else Serial.println("[RAW 20ms ] 실패: " + rawError);
  } else if (step == 2) {
    float t = dht22->readTemperature(false);   // 섭씨
    float f = dht22->readTemperature(true);    // 화씨 (같은 측정값 재사용)
    float h = dht22->readHumidity();
    if (isnan(t) || isnan(h)) Serial.println("[LIB DHT22] NaN (읽기 실패 — 응답 없음 또는 체크섬 오류)");
    else Serial.println("[LIB DHT22] T=" + String(t, 2) + " C (화씨 " + String(f, 2) + " F), H=" + String(h, 2) + " %");
  } else {
    float t = dht11->readTemperature(false);
    float h = dht11->readHumidity();
    if (isnan(t) || isnan(h)) Serial.println("[LIB DHT11] NaN (읽기 실패)");
    else Serial.println("[LIB DHT11] T=" + String(t, 2) + " C, H=" + String(h, 2) + " %");
    Serial.println("------------------------------------------------");
  }
  step = (step + 1) % 4;
}
