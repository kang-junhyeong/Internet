/*
 * ==================================================================
 * 코드명   : IO04_TempRGBBands
 * 분류     : [자체] 복합 응용 (교재 실험 6-1 TMP36 / 6-3 DHT22 + 4장 RGB 결합)
 * 구현 기능: 온도에 따라 RGB LED 색 표시
 *            온도 < LOW_TEMP → 파랑(BLUE),  LOW_TEMP ~ HIGH_TEMP → 초록(GREEN),  > HIGH_TEMP → 빨강(RED)
 *            센서 선택: DHT22(D7) 또는 TMP36(A0) — 수정 구간 tempSensor 또는 시리얼 DHT / TMP 명령
 *            시리얼로 기준 온도 변경: LOW 18 / HIGH 26,  S = 상태
 * 장/주차  : 6장 아날로그 입력·온습도 + 4장 RGB / 복합
 * 출처     : 자체 제작 (참고: CH06_01_TMP36(공식), CH06_03_DHT22, CH06_05_VarR_RGBLED)
 * 준비 부품: NodeMCU 1, DHT22 1 (또는 TMP36 1), RGB LED(캐소드 공통) 1, 220Ω 3
 *            (DHT22 모듈이 아닌 4핀 단품이면 DATA-3V3 사이 10kΩ 풀업)
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  :
 *   | 부품     | 부품 핀       | NodeMCU          |
 *   |----------|---------------|------------------|
 *   | DHT22    | DATA          | D7 (GPIO13)      |
 *   |          | VCC/GND       | 3V3 / GND        |
 *   | TMP36    | Vout(가운데)  | A0               |
 *   |          | +Vs / GND     | 3V3 / GND        |
 *   | RGB LED  | R / G / B     | D1 / D2 / D3 (각 220Ω) |
 *   |          | 공통(-)       | GND              |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: TMP   /   LOW 18   /   HIGH 25   /   S
 * 예상 출력: [DHT22] 온도 24.5 C → GREEN (기준 20.0 / 27.0)
 *            센서 변경 → TMP36(A0)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → tempSensor(1=DHT22, 2=TMP36), LOW_TEMP, HIGH_TEMP, 핀, 주기
 * 원본 대비: 해당 없음(자체 제작). TMP36 공식 = (ADC*3.3/1023)*100-50 (교재와 동일)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h" // DHT 라이브러리 삽입

// ===== [시험 수정 구간] =====
int tempSensor = 1;          // 1 = DHT22(D7),  2 = TMP36(A0)
float LOW_TEMP  = 20.0;      // 이 값 미만 → 파랑
float HIGH_TEMP = 27.0;      // 이 값 초과 → 빨강 (그 사이 → 초록)
const int DHTPin = 13;       // D7 DHT22 DATA
#define DHTType DHT22        // DHT11 이면 DHT11
const int tmp36TempPin = 0;  // A0 TMP36
const int rLedPin = 5;       // D1 빨강
const int gLedPin = 4;       // D2 초록
const int bLedPin = 0;       // D3 파랑
const unsigned long INTERVAL = 2000; // 측정 주기(ms) — DHT22는 2초 이상
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);    // DHT 객체 생성
unsigned long lastTime = 0;  // 이전 측정 시간

// RGB 3색 켜기/끄기
void RGBLED_Set(int r, int g, int b) {
  digitalWrite(rLedPin, r);
  digitalWrite(gLedPin, g);
  digitalWrite(bLedPin, b);
}

// 선택된 센서로 온도(C) 읽기, 실패 시 NAN
float readTempC() {
  if (tempSensor == 1) {
    return dht.readTemperature();              // DHT22 섭씨 (실패하면 NAN)
  } else {
    int adcValue = analogRead(tmp36TempPin);   // 0~1023
    float voltage = adcValue * 3.3 / 1023.0;   // 전압(V)
    return voltage * 100 - 50;                 // 10mV/C, 0.5V = 0C
  }
}

// 센서 이름
String sensorName() {
  return (tempSensor == 1) ? "DHT22" : "TMP36";
}

// 온도를 측정하여 색 결정 + 출력
void measureAndShow() {
  float t = readTempC();
  if (isnan(t)) {
    Serial.println("[" + sensorName() + "] 센서 읽기 실패 ! (배선/풀업 확인)");
    RGBLED_Set(LOW, LOW, LOW);
    return;
  }
  String colorString;
  if (t < LOW_TEMP)       { RGBLED_Set(LOW, LOW, HIGH); colorString = "BLUE";  }
  else if (t > HIGH_TEMP) { RGBLED_Set(HIGH, LOW, LOW); colorString = "RED";   }
  else                    { RGBLED_Set(LOW, HIGH, LOW); colorString = "GREEN"; }

  Serial.println("[" + sensorName() + "] 온도 " + String(t, 1) + " C → " + colorString
                 + " (기준 " + String(LOW_TEMP, 1) + " / " + String(HIGH_TEMP, 1) + ")");
}

// 시리얼 명령 처리
void processCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd == "DHT") {
    tempSensor = 1;
    Serial.println("센서 변경 → DHT22(D7)");
  } else if (cmd == "TMP") {
    tempSensor = 2;
    Serial.println("센서 변경 → TMP36(A0)");
  } else if (cmd.startsWith("LOW ")) {
    float v = cmd.substring(4).toFloat();
    if (v < HIGH_TEMP) { LOW_TEMP = v; Serial.println("LOW_TEMP → " + String(LOW_TEMP, 1)); }
    else Serial.println("LOW는 HIGH(" + String(HIGH_TEMP, 1) + ")보다 작아야 함");
  } else if (cmd.startsWith("HIGH ")) {
    float v = cmd.substring(5).toFloat();
    if (v > LOW_TEMP) { HIGH_TEMP = v; Serial.println("HIGH_TEMP → " + String(HIGH_TEMP, 1)); }
    else Serial.println("HIGH는 LOW(" + String(LOW_TEMP, 1) + ")보다 커야 함");
  } else if (cmd == "S") {
    Serial.println("[상태] 센서 " + sensorName() + ", 기준 " + String(LOW_TEMP, 1) + " / " + String(HIGH_TEMP, 1)
                   + ", 주기 " + String(INTERVAL) + " ms");
  } else if (cmd.length() > 0) {
    Serial.println("명령: DHT | TMP | LOW 값 | HIGH 값 | S");
    return;
  }
  measureAndShow();          // 변경 즉시 반영
}

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Set(LOW, LOW, LOW);
  dht.begin();               // DHT 초기화
  Serial.println();
  Serial.println("===== 온도 → RGB 색 구간 =====");
  Serial.println("명령: DHT | TMP | LOW 값 | HIGH 값 | S");
}

void loop() {
  if (Serial.available()) {
    processCommand(Serial.readStringUntil('\n'));
  }
  if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();
    measureAndShow();
  }
}
