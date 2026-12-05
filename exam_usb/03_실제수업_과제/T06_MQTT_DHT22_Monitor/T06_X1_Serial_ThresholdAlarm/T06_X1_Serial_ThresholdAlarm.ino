/*
 * ==================================================================
 * 코드명   : T06_X1_Serial_ThresholdAlarm
 * 분류     : [자체] 과제 6주 응용 — 온도/습도 임계값 경보 LED (시리얼판)
 * 구현 기능: MEASURE_INTERVAL(2초)마다 DHT22 온도·습도, TMP36 온도 측정.
 *            DHT 온도 > tempHigh 또는 습도 > humiHigh 이면 경보 LED(D5) ON + "[경보]" 출력, 정상 복귀 시 OFF.
 *            명령: dhtTemp / dhtHumi / dhtTempHumi / tmp36Temp (원 과제 그대로 즉시 응답),
 *                  setTemp 28.5 / setHumi 70 (임계값 변경), status (현재값·임계값), auto on|off (주기 출력)
 * 장/주차  : 6장 아날로그 입력 / 과제 6주 응용
 * 출처     : survey/TASKS.md 6.png (자체 확장), original_code/CH06
 * 준비 부품: NodeMCU 1, DHT22 1, TMP36 1, LED 1 + 220Ω
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : DHT22 DATA-D7(GPIO13) / TMP36 Vout-A0 / 경보 LED(+)-220Ω-D5(GPIO14), LED(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: setTemp 25 / status / auto on / dhtTemp
 * 예상 출력: [경보] 온도 26.10 > 25.00  → LED ON  /  [정상] 경보 해제 → LED OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 임계값 기본값, MEASURE_INTERVAL, 히스테리시스(HYST)
 * 원본 대비: 자체 응용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h"

// ===== [시험 수정 구간] =====
const int DHTPin = 13;        // D7
#define DHTType DHT22
const int tmp36TempPin = A0;
const int alarmLedPin = 14;   // D5 경보 LED
const float VREF = 3.3;
float tempHigh = 28.0;        // 온도 경보 기준(℃)
float humiHigh = 70.0;        // 습도 경보 기준(%)
const float HYST = 0.5;       // 해제 여유 (기준-HYST 아래로 내려가야 해제 → 깜빡임 방지)
const unsigned long MEASURE_INTERVAL = 2000; // 측정 주기(ms), DHT22는 2초 이상 권장
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType);
float lastT = NAN, lastH = NAN;  // 마지막 측정값
boolean alarmOn = false;
boolean autoPrint = false;       // 주기 출력 여부
unsigned long lastTime = 0;

// TMP36 온도 읽기 (교수님 변환식)
float readTmp36() {
  int getTempC = analogRead(tmp36TempPin);
  return getTempC * VREF / 1023.0 * 100 - 50;
}

// 측정 + 경보 판정
void measureAndCheck() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
  lastT = t; lastH = h;
  if (autoPrint) Serial.println("T=" + String(t) + " *C  H=" + String(h) + " %  TMP36=" + String(readTmp36()) + " *C");

  boolean over = (t > tempHigh) || (h > humiHigh);
  boolean clear = (t < tempHigh - HYST) && (h < humiHigh - HYST);
  if (!alarmOn && over) {
    alarmOn = true;
    digitalWrite(alarmLedPin, HIGH);
    if (t > tempHigh) Serial.println("[경보] 온도 " + String(t) + " > " + String(tempHigh) + " → LED ON");
    if (h > humiHigh) Serial.println("[경보] 습도 " + String(h) + " > " + String(humiHigh) + " → LED ON");
  } else if (alarmOn && clear) {
    alarmOn = false;
    digitalWrite(alarmLedPin, LOW);
    Serial.println("[정상] 경보 해제 → LED OFF");
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
void processCommand(String cmd) {
  if (cmd.equalsIgnoreCase("dhtTemp")) Serial.println("[Gauge1 DHT 온도] " + String(lastT) + " *C");
  else if (cmd.equalsIgnoreCase("dhtHumi")) Serial.println("[Gauge2 DHT 습도] " + String(lastH) + " %");
  else if (cmd.equalsIgnoreCase("dhtTempHumi")) {
    Serial.println("[Gauge1 DHT 온도] " + String(lastT) + " *C");
    Serial.println("[Gauge2 DHT 습도] " + String(lastH) + " %");
  }
  else if (cmd.equalsIgnoreCase("tmp36Temp")) Serial.println("[Gauge3 TMP36 온도] " + String(readTmp36()) + " *C");
  else if (cmd.startsWith("setTemp ")) { tempHigh = cmd.substring(8).toFloat(); Serial.println("온도 기준 = " + String(tempHigh)); measureAndCheck(); }
  else if (cmd.startsWith("setHumi ")) { humiHigh = cmd.substring(8).toFloat(); Serial.println("습도 기준 = " + String(humiHigh)); measureAndCheck(); }
  else if (cmd.equalsIgnoreCase("status")) {
    Serial.println("T=" + String(lastT) + " H=" + String(lastH) + " | 기준 T>" + String(tempHigh) + " H>" + String(humiHigh) + " | 경보 " + (alarmOn ? "ON" : "OFF"));
  }
  else if (cmd.equalsIgnoreCase("auto on"))  { autoPrint = true;  Serial.println("주기 출력 ON"); }
  else if (cmd.equalsIgnoreCase("auto off")) { autoPrint = false; Serial.println("주기 출력 OFF"); }
  else Serial.println("명령: dhtTemp/dhtHumi/dhtTempHumi/tmp36Temp/setTemp x/setHumi x/status/auto on|off");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(alarmLedPin, OUTPUT);
  digitalWrite(alarmLedPin, LOW);
  dht.begin();
  Serial.println("\n=== 온습도 경보 (기준 T>" + String(tempHigh) + ", H>" + String(humiHigh) + ") ===");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) { Serial.println("> " + cmd); processCommand(cmd); }
  }
  if (millis() - lastTime >= MEASURE_INTERVAL) {
    lastTime = millis();
    measureAndCheck();
  }
}
