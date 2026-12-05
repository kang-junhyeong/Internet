/*
 * ==================================================================
 * 코드명   : CH06_X02_TempThreshold_RGB
 * 분류     : [자체] 보충 — 온도 임계값에 따른 LED/RGB LED 색 표시
 * 구현 기능: 2초마다 온도(TMP36 또는 DHT22 선택)를 읽어
 *            온도 < LOW_TEMP → 파랑 / LOW_TEMP~HIGH_TEMP → 초록 / > HIGH_TEMP → 빨강 + 경고 LED(D5) ON
 *            시리얼로 "LOW 22", "HIGH 28" 을 보내면 임계값 변경
 * 장/주차  : 6장 아날로그 입력 + 4장 디지털 출력(RGB) / 6주
 * 출처     : 자체 제작 (CH06_01_TMP36, CH06_03_DHT22, CH06_05_VarR_RGBLED 의 RGBLED_Display 구조 응용)
 * 준비 부품: NodeMCU 1, TMP36 1 (또는 DHT22 1), 캐소드 공통형 RGB LED 1, LED 1, 220옴 저항 4
 * 라이브러리: DHT sensor library(Adafruit) + Adafruit Unified Sensor (TMP36만 써도 include 는 필요)
 * 핀 연결  : TMP36 1-3V, 2-A0, 3-GND   또는   DHT22 1-3V, 2-D7(GPIO13), 4-GND
 *            RGB R-220옴-D1, G-220옴-D2, B-220옴-D3, COM-GND / 경고 LED D5-220옴-LED-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: LOW 22   /   HIGH 28   /   (아무 입력 없이 자동 동작)
 * 예상 출력: Temp: 26.40 C  [LOW=20.0, HIGH=28.0] → 정상(초록)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → USE_DHT22(센서 선택), 임계값, 핀, 주기
 * 원본 대비: 해당 없음 (자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include "DHT.h"

// ===== [시험 수정 구간] =====
const bool USE_DHT22 = false;        // false: TMP36(A0) 사용 / true: DHT22(D7) 사용
const int tmp36TempPin = A0;         // TMP36 출력 핀
const int DHTPin = D7;               // DHT22 DATA 핀 (GPIO13)
#define DHTType DHT22                // DHT11 이면 DHT11
const int rLedPin = D1;              // RGB 빨강 (GPIO5)
const int gLedPin = D2;              // RGB 초록 (GPIO4)
const int bLedPin = D3;              // RGB 파랑 (GPIO0)
const int alarmLedPin = D5;          // 경고 LED (GPIO14, 정논리)
float LOW_TEMP = 20.0;               // 이 값 미만 → 파랑(저온)
float HIGH_TEMP = 28.0;              // 이 값 초과 → 빨강(고온) + 경고 LED
const unsigned long INTERVAL = 2000; // 측정 주기(ms)
// ===== [수정 구간 끝] =====

DHT dht(DHTPin, DHTType); // DHT 객체 생성
unsigned long lastTime = 0;

// 핀·센서 초기화
void setup() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  pinMode(alarmLedPin, OUTPUT);
  setColor(LOW, LOW, LOW);
  digitalWrite(alarmLedPin, LOW);

  Serial.begin(115200);
  Serial.println();
  if (USE_DHT22) {
    dht.begin();
    Serial.println("센서: DHT22 (D7)");
  } else {
    Serial.println("센서: TMP36 (A0)");
  }
  Serial.println("임계값 변경: LOW 22 / HIGH 28");
}

// 시리얼 명령 처리 + 주기적 온도 판정
void loop() {
  checkSerial();

  if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();

    float t = readTemp();
    if (isnan(t)) {
      Serial.println("온도 읽기 실패 !");
      return;
    }

    Serial.print("Temp: " + String(t) + " C  [LOW=" + String(LOW_TEMP, 1) + ", HIGH=" + String(HIGH_TEMP, 1) + "] → ");
    if (t < LOW_TEMP) {
      setColor(LOW, LOW, HIGH);          // 파랑
      digitalWrite(alarmLedPin, LOW);
      Serial.println("저온(파랑)");
    } else if (t > HIGH_TEMP) {
      setColor(HIGH, LOW, LOW);          // 빨강
      digitalWrite(alarmLedPin, HIGH);   // 경고 LED ON
      Serial.println("고온(빨강) 경고!");
    } else {
      setColor(LOW, HIGH, LOW);          // 초록
      digitalWrite(alarmLedPin, LOW);
      Serial.println("정상(초록)");
    }
  }
}

// 선택된 센서에서 섭씨 온도 읽기 (실패 시 NAN)
float readTemp() {
  if (USE_DHT22) {
    return dht.readTemperature(); // 섭씨 (false 기본값)
  }
  int getTempC = analogRead(tmp36TempPin);  // ADC 원시값
  float voltage = getTempC * 3.3 / 1023.0;  // 전압
  return voltage * 100 - 50;                // TMP36 온도
}

// RGB LED 각 색 ON/OFF
void setColor(int r, int g, int b) {
  digitalWrite(rLedPin, r);
  digitalWrite(gLedPin, g);
  digitalWrite(bLedPin, b);
}

// "LOW 22" / "HIGH 28" 명령으로 임계값 변경
void checkSerial() {
  if (!Serial.available()) return;
  String rcvString = Serial.readStringUntil('\n');
  rcvString.trim();               // \r, 공백 제거
  rcvString.toUpperCase();
  if (rcvString.length() == 0) return;

  int sp = rcvString.indexOf(' ');
  if (sp < 0) {
    Serial.println("형식: LOW 22 또는 HIGH 28");
    return;
  }
  String cmd = rcvString.substring(0, sp);
  float val = rcvString.substring(sp + 1).toFloat();

  // ===== [시험 수정 구간: 명령 처리] =====
  if (cmd == "LOW") {
    LOW_TEMP = val;
    Serial.println("LOW_TEMP = " + String(LOW_TEMP, 1));
  } else if (cmd == "HIGH") {
    HIGH_TEMP = val;
    Serial.println("HIGH_TEMP = " + String(HIGH_TEMP, 1));
  } else {
    Serial.println("알 수 없는 명령: " + cmd);
  }
  // ===== [수정 구간 끝] =====
  if (LOW_TEMP > HIGH_TEMP) Serial.println("주의: LOW 가 HIGH 보다 큽니다");
}
