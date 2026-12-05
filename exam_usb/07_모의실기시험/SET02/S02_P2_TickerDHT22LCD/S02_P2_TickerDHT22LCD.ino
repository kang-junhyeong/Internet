/*
 * ==================================================================
 * 코드명   : S02_P2_TickerDHT22LCD
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET02 문제 2
 * 구현 기능: Ticker 타이머 인터럽트로 3초마다 DHT22 측정 → I2C LCD + 시리얼 출력
 *            LCD 1행 "T:24.5C H:40.1%", 2행 "N:12 P:3s" (측정 횟수, 주기)
 *            시리얼 명령: stop(측정 정지, LCD 2행 "STOP") / start(재시작) / P n (주기 n초로 변경, 1~60)
 *            측정 실패(NaN) 시 LCD 1행 "DHT ERROR", 시리얼 "DHT22 읽기 실패"
 * 장/주차  : 9장 타이머 인터럽트(Ticker) / 10주 + 6장 DHT22 + 10장 I2C LCD
 * 출처     : 자체 작성 — SET02/PROBLEM.md. Ticker attach/detach 는 교재 실험 9-1, 플래그 패턴은 실험 9-6,
 *            DHT 사용법 교재 실험 6-2, LCD 교재 10장
 * 준비 부품: NodeMCU 1, DHT22(AM2302) 1, I2C 문자 LCD 16x2 1
 * 라이브러리: Ticker(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor, Wire, LiquidCrystal I2C
 * 핀 연결  : DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND (단품 센서면 DATA-3V3 10kΩ 풀업)
 *            LCD VCC-VIN, GND-GND, SCL-D1, SDA-D2 (0x27)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: stop  /  start  /  P 5  /  P 0 (범위 오류)
 * 예상 출력: [1] T=24.5C H=40.1%      (3초마다)
 *            P 5   → 주기 변경: 5초
 *            stop  → 측정 정지        start → 측정 시작 (주기 5초)
 *            P 0   → 범위 오류: 1~60
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → DHTPin, DHTType, 기본 주기, LCD 주소
 * 원본 대비: 해당 없음(자체 작성)
 * 주의     : Ticker 콜백(인터럽트 문맥)에서 DHT 읽기·Serial·LCD 금지 → 플래그만 세우고 loop에서 처리
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define DHTPin  13           // D7(GPIO13)
#define DHTType DHT22        // DHT11 이면 DHT11
#define lcdAddress 0x27
#define lcdColumns 16
#define lcdRows    2
int periodSec = 3;           // 기본 측정 주기(초)
const int PERIOD_MIN = 1;    // 주기 최소
const int PERIOD_MAX = 60;   // 주기 최대
// ===== [수정 구간 끝] =====

#include <Ticker.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

Ticker dhtTicker;                        // Ticker 객체
DHT dht(DHTPin, DHTType);                // DHT 객체
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);

volatile boolean readFlag = false;       // Ticker → loop 플래그
boolean running = true;                  // 측정 중인지
int readCount = 0;                       // 측정 횟수

// Ticker 콜백: 플래그만 세움 (여기서 DHT/Serial/LCD 사용 금지)
void setReadFlag() {
  readFlag = true;
}

// LCD 한 행 출력 (16칸 공백으로 덮어써서 이전 글자 지움)
void lcdLine(int row, String text) {
  while (text.length() < lcdColumns) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text.substring(0, lcdColumns));
}

// 2행 상태 표시
void showStatus() {
  if (running) lcdLine(1, "N:" + String(readCount) + " P:" + String(periodSec) + "s");
  else lcdLine(1, "STOP N:" + String(readCount));
}

// DHT22 측정 → LCD/시리얼 출력
void readAndShow() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  readCount++;
  if (isnan(h) || isnan(t)) {
    Serial.println("[" + String(readCount) + "] DHT22 읽기 실패");
    lcdLine(0, "DHT ERROR");
  } else {
    Serial.println("[" + String(readCount) + "] T=" + String(t, 1) + "C H=" + String(h, 1) + "%");
    lcdLine(0, "T:" + String(t, 1) + "C H:" + String(h, 1) + "%");
  }
  showStatus();
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  lcd.init();
  lcd.backlight();
  lcdLine(0, "DHT22 + Ticker");
  lcdLine(1, "Wait " + String(periodSec) + "s...");
  delay(200);
  Serial.println();
  Serial.println("명령: stop / start / P n (n=1~60초)");
  dhtTicker.attach(periodSec, setReadFlag);   // periodSec 초마다 콜백
}

void loop() {
  // 1) Ticker 플래그 → 측정
  if (readFlag) {
    readFlag = false;
    readAndShow();
  }

  // 2) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) processCommand(cmd);
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// stop / start / P n
void processCommand(String cmd) {
  if (cmd == "stop") {
    dhtTicker.detach();                      // 타이머 정지
    running = false;
    Serial.println("측정 정지");
    showStatus();
  } else if (cmd == "start") {
    dhtTicker.attach(periodSec, setReadFlag);
    running = true;
    Serial.println("측정 시작 (주기 " + String(periodSec) + "초)");
    showStatus();
  } else if (cmd.startsWith("P ") || cmd.startsWith("p ")) {
    int p = cmd.substring(2).toInt();
    if (p < PERIOD_MIN || p > PERIOD_MAX) {
      Serial.println("범위 오류: " + String(PERIOD_MIN) + "~" + String(PERIOD_MAX));
      return;
    }
    periodSec = p;
    if (running) {
      dhtTicker.detach();
      dhtTicker.attach(periodSec, setReadFlag);   // 새 주기로 다시 시작
    }
    Serial.println("주기 변경: " + String(periodSec) + "초");
    showStatus();
  } else {
    Serial.println("알 수 없는 명령: " + cmd);
  }
}
// ===== [수정 구간 끝] =====
