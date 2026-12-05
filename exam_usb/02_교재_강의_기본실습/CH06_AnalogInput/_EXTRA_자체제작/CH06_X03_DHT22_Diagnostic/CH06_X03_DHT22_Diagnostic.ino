/*
 * ==================================================================
 * 코드명   : CH06_X03_DHT22_Diagnostic
 * 분류     : [자체] 보충 — DHT22 이상값(예: 140.7C / 54.0%) 진단용
 * 구현 기능: 2.5초 간격으로 아래 3가지를 번갈아 출력해 원인을 좁힌다
 *            [A] 라이브러리 없이 센서 40비트 원시 데이터 5바이트를 직접 읽어
 *                - 체크섬 확인, DHT22 방식 / DHT11 방식으로 각각 해석, 프레임 형태로 센서 종류 추정
 *            [B] Adafruit 라이브러리 값: readTemperature(false)=섭씨, readTemperature(true)=화씨, readHumidity, isnan 검사
 *            [C] A0 원시값과 TMP36 공식 환산값 (온도가 사실 A0/TMP36 쪽에서 나온 것은 아닌지 확인)
 * 장/주차  : 6장 아날로그 입력(온습도 센서) / 6주
 * 출처     : 자체 제작 (CH06_03_DHT22 기반, DHT22/DHT11 데이터 형식은 센서 데이터시트 기준)
 * 준비 부품: NodeMCU 1, DHT22(AM2302) 1 (센서 단품이면 10k옴 풀업 저항 1)
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 1(VCC)-3V3, 2(DATA)-D7(GPIO13), 3-NC, 4(GND)-GND
 *            DATA-3V3 사이 10k옴 풀업 (3핀 모듈형은 보통 풀업 내장 → 생략 가능)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (자동 반복)
 * 예상 출력: [A] RAW: 02 1C 00 F7 15  체크섬 OK
 *                DHT22 해석: 54.0 %, 24.7 C   / DHT11 해석: 4.8 %, 0.7 C
 *                → 프레임 형태: DHT22 형식 (DHTType=DHT22 가 맞음)
 *            [B] LIB(DHT22): H=54.00 %  T=24.70 C  (화씨 76.46 F)
 *            [C] A0 raw=12 → TMP36 공식 환산 -48.1 C (A0 미사용이면 무시)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHTPin, DHTType, 주기
 * 원본 대비: 해당 없음 (자체 제작)
 *
 * ---- 이상값 점검 목록 (140.7C, 54.0% 같은 값이 나올 때) ----
 *  1) 타입 불일치: DHT11 센서(파란색, 4핀 간격 넓음)를 DHT22 로 선언하거나 반대이면 값이 터무니없음.
 *     [A] 의 "프레임 형태" 결과를 보고 #define DHTType 을 맞춘다. (DHT22 흰색, DHT11 파란색이 보통)
 *  2) 섭씨/화씨: readTemperature(true) 는 화씨. 140.7F = 60.4C. 반드시 readTemperature() 또는 (false) 사용.
 *  3) 읽기 주기: DHT22 는 2초 이상 간격. 너무 자주 읽으면 이전 값/실패(NaN).
 *  4) isnan 검사: 실패값(NaN)을 그대로 출력·계산하지 말 것.
 *  5) 배선: VCC 는 3V3, GND 공통, DATA 는 D7(GPIO13). 강의 조각의 DHTPin=21 은 ESP8266 에 없는 핀(오류).
 *     DATA 풀업(10k옴)이 없으면 비트 오류·실패가 잦음. 선이 길면(>1m) 오류 증가.
 *  6) 다른 센서 값 혼동: TMP36 공식(ADC*3.3/1023*100-50)을 A0 가 떠 있는(미연결) 상태나 가변저항에 적용하면
 *     ADC≈591 일 때 140.7C 가 나온다. TMP36 을 거꾸로(VCC/GND 반대) 꽂으면 센서가 뜨거워지고 큰 값이 나옴 → [C] 확인.
 *  7) 체크섬 FAIL 이 반복되면 배선/풀업/전원 문제. 체크섬 OK 인데 DHT22 해석 값이 이상하면 센서 불량 또는 타입 문제.
 *  8) 핀 충돌: D7 을 다른 장치(서보, RC522 MOSI, HC-06 TX 등)와 같이 쓰고 있지 않은지 확인.
 *
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h"

// ===== [시험 수정 구간] =====
const int DHTPin = 13;               // D7 (GPIO13)
#define DHTType DHT22                // 사용 중이라고 생각하는 타입 (DHT11 / DHT22)
const unsigned long INTERVAL = 2500; // 각 단계 간격(ms) — 센서는 2초 이상 간격으로만 읽음
const int START_LOW_MS = 18;         // 시작 신호 LOW 시간(ms): DHT11 18ms 이상, DHT22 1~20ms → 18이면 둘 다 가능
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);   // 라이브러리 객체
byte raw[5];                // 원시 데이터 5바이트 (습도H, 습도L, 온도H, 온도L, 체크섬)
unsigned long lastTime = 0; // 이전 단계 시각
int step = 0;               // 0: 원시 데이터, 1: 라이브러리, 2: A0
const unsigned long TIMEOUT_MARK = 0xFFFFFFFF; // levelTime() 시간초과 표시값

// 초기화 및 안내 출력
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println("==== DHT 진단 시작 ====");
  Serial.println("DHTPin=" + String(DHTPin) + " (13=D7)  선언 타입=" + String(DHTType == DHT22 ? "DHT22" : "DHT11"));
  dht.begin();
  delay(2000); // 전원 인가 후 센서 안정화
}

// 단계별 진단 반복
void loop() {
  if (millis() - lastTime < INTERVAL) return;
  lastTime = millis();

  if (step == 0) diagRaw();
  else if (step == 1) diagLibrary();
  else diagA0();

  step++;
  if (step > 2) {
    step = 0;
    Serial.println("----------------------------------------");
  }
}

// [A] 원시 40비트를 읽고 두 방식으로 해석
void diagRaw() {
  if (!readRaw()) {
    Serial.println("[A] RAW 읽기 실패 (센서 응답 없음/시간초과) → 배선, 핀 번호, 전원, 풀업 확인");
    return;
  }
  Serial.print("[A] RAW:");
  for (int i = 0; i < 5; i++) {
    Serial.print(" ");
    if (raw[i] < 16) Serial.print("0");
    Serial.print(raw[i], HEX);
  }
  byte sum = (byte)(raw[0] + raw[1] + raw[2] + raw[3]);
  bool sumOk = (sum == raw[4]);
  Serial.println(sumOk ? "  체크섬 OK" : "  체크섬 FAIL (계산=" + String(sum, HEX) + ") → 배선/풀업/전원 문제");

  // DHT22 방식: 16비트 값 x 0.1, 온도 최상위 비트는 부호
  float h22 = ((raw[0] << 8) | raw[1]) * 0.1;
  float t22 = (((raw[2] & 0x7F) << 8) | raw[3]) * 0.1;
  if (raw[2] & 0x80) t22 = -t22;
  // DHT11 방식: 정수 바이트 + 소수 바이트
  float h11 = raw[0] + raw[1] * 0.1;
  float t11 = raw[2] + (raw[3] & 0x0F) * 0.1;

  Serial.println("    DHT22 해석: " + String(h22, 1) + " %, " + String(t22, 1) + " C   / DHT11 해석: "
                 + String(h11, 1) + " %, " + String(t11, 1) + " C");

  // 프레임 형태로 센서 종류 추정: DHT22 는 습도*10 <= 1000 이라 상위 바이트가 0~3
  Serial.print("    → 프레임 형태: ");
  if (raw[0] <= 3 && (raw[2] & 0x7F) <= 3) {
    Serial.println("DHT22 형식" + String(DHTType == DHT22 ? " (DHTType=DHT22 가 맞음)" : " → DHTType 을 DHT22 로 바꾸세요"));
  } else if (raw[0] >= 5 && raw[0] <= 100 && raw[2] <= 60) {
    Serial.println("DHT11 형식" + String(DHTType == DHT11 ? " (DHTType=DHT11 이 맞음)" : " → DHTType 을 DHT11 로 바꾸세요"));
  } else {
    Serial.println("판단 불가 (비트 오류/센서 불량 의심)");
  }
  if (sumOk && (h22 > 100 || t22 > 80 || t22 < -40)) {
    Serial.println("    ※ DHT22 범위(-40~80C, 0~100%) 밖 → 타입 불일치 또는 센서 불량");
  }
}

// [B] Adafruit 라이브러리 값 (섭씨/화씨/습도)
void diagLibrary() {
  float h = dht.readHumidity();          // 습도
  float t = dht.readTemperature(false);  // 섭씨 (false = 섭씨, 기본값)
  float f = dht.readTemperature(true);   // 화씨 (비교용)
  String typeName = (DHTType == DHT22) ? "DHT22" : "DHT11";
  if (isnan(h) || isnan(t)) {
    Serial.println("[B] LIB(" + typeName + "): 읽기 실패 (NaN) → 값 사용 금지, 배선/타입/주기 확인");
    return;
  }
  Serial.println("[B] LIB(" + typeName + "): H=" + String(h) + " %  T=" + String(t) + " C  (화씨 " + String(f) + " F)");
  if (t > 80 || t < -40 || h > 100 || h < 0) {
    Serial.println("    ※ 비정상 범위 → 타입 선언([A] 결과), 화씨 사용 여부 확인");
  }
}

// [C] A0 원시값과 TMP36 공식 환산 (온도 출처 혼동 확인)
void diagA0() {
  int adc = analogRead(A0);
  float tC = adc * 3.3 / 1023.0 * 100 - 50;
  Serial.println("[C] A0 raw=" + String(adc) + " → TMP36 공식 환산 " + String(tC, 1) + " C (A0 미사용이면 무시)");
  if (tC > 60) Serial.println("    ※ TMP36 이 거꾸로 꽂혔거나 A0 에 다른 신호(가변저항/떠 있음)가 들어옴");
}

// 핀이 level 상태로 머무는 시간(us) 측정, 시간초과면 TIMEOUT_MARK
unsigned long levelTime(int level, unsigned long timeoutUs) {
  unsigned long start = micros();
  while (digitalRead(DHTPin) == level) {
    if (micros() - start > timeoutUs) return TIMEOUT_MARK;
  }
  return micros() - start;
}

// 라이브러리 없이 40비트 직접 읽기 (성공 true)
bool readRaw() {
  for (int i = 0; i < 5; i++) raw[i] = 0;

  // 1) 시작 신호: LOW 유지 후 해제
  pinMode(DHTPin, INPUT_PULLUP);
  delay(1);
  pinMode(DHTPin, OUTPUT);
  digitalWrite(DHTPin, LOW);
  delay(START_LOW_MS);
  pinMode(DHTPin, INPUT_PULLUP);
  delayMicroseconds(55);

  bool ok = true;
  noInterrupts(); // 약 5ms 동안 타이밍 보호
  // 2) 센서 응답: LOW 약 80us, HIGH 약 80us
  if (levelTime(LOW, 1000) == TIMEOUT_MARK) ok = false;
  if (ok && levelTime(HIGH, 1000) == TIMEOUT_MARK) ok = false;
  // 3) 40비트: 각 비트 LOW 약 50us + HIGH 26~28us(0) 또는 70us(1)
  for (int i = 0; ok && i < 40; i++) {
    unsigned long lowT = levelTime(LOW, 1000);
    unsigned long highT = levelTime(HIGH, 1000);
    if (lowT == TIMEOUT_MARK || highT == TIMEOUT_MARK) {
      ok = false;
      break;
    }
    raw[i / 8] <<= 1;
    if (highT > lowT) raw[i / 8] |= 1; // HIGH 가 LOW 보다 길면 1
  }
  interrupts();
  return ok;
}
