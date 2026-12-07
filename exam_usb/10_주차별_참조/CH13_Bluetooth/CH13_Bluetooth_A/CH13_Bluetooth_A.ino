// ============================================================
// CH13 / 패턴 A — HC-06으로 명령 수신 후 처리/회신
// [키워드] Bluetooth, @CMD#VAL!, LED, RGB, TMP
// [동작] 프레임 수신 → FrameAnalysis → 출력/회신
// [배선] HC-06 TXD D6 RXD D7 GND 공통, 모듈 전원 확인; LED D5, RGB D1/D2/D3, TMP36 A0
// [공통] Bluetooth_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "Bluetooth_Common.h"
// GLOBAL: RxPin, TxPin, BT_BAUD, ledPin, rLedPin, gLedPin, bLedPin, frameStr
// FUNCTION: GetResponse, FrameAnalysis
// SETUP: Serial.begin(115200); Serial3.begin(BT_BAUD); analogWriteRange(1023); pinMode(ledPin, OUTPUT); digitalWrite(ledPin, LOW); pinMode(rLedPin, OUTPUT); analogWrite(rLedPin, 0); pinMode(gLedPin, OUTPUT); analogWrite(gLedPin, 0); pinMode(bLedPin, OUTPUT); analogWrite(bLedPin, 0)
// LOOP: 프레임 수신 → FrameAnalysis → 출력/회신 (해당 조건문과 처리 부분 복사).
// [수정] 보레이트/프레임/명령 수정. PC 블루투스 또는 휴대폰 필요.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define RxPin 12 // [수정] D6
#define TxPin 13 // [수정] D7

// ===== [1. INCLUDE] =====
#include "Bluetooth_Common.h"


// ===== [시험 수정 구간] =====

// ===== [2. GLOBAL] =====
#define BT_BAUD   38400  // 과제 13주: 57600으로 변경
#define ledPin      14   // D5 — 외부 LED
#define rLedPin      5   // D1 — R
#define gLedPin      4   // D2 — G
#define bLedPin      0   // D3 — B
// ===== [수정 구간 끝] =====


String frameStr = "";

// TMP36 온도 측정 → "@TMP#값!" 문자열 반환

// ===== [3. FUNCTION] =====
String GetResponse(String sensorName) {
  if (sensorName == "TMP") {
    int   raw     = analogRead(A0);
    float voltage = raw * 3.3 / 1023.0;
    float tempC   = (voltage - 0.5) * 100.0;
    return "@TMP#" + String(tempC, 1) + "!";
  }
  return "@ERR#UNKNOWN!";
}

// "@CMD#VAL" 프레임 분석 및 처리
void FrameAnalysis(String frame) {
  // 프레임 시작 확인
  if (frame.indexOf('@') != 0) {
    Serial.println("프레임 오류: " + frame);
    return;
  }

  int atIdx  = frame.indexOf('@');
  int hashIdx = frame.indexOf('#');
  if (atIdx < 0 || hashIdx < 0 || hashIdx <= atIdx) {
    Serial.println("파싱 오류: " + frame);
    return;
  }

  String sensorName  = frame.substring(atIdx + 1, hashIdx);
  String sensorValue = frame.substring(hashIdx + 1);

  Serial.println("CMD=" + sensorName + "  VAL=" + sensorValue);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (sensorName == "LED") {
    if (sensorValue == "1") {
      digitalWrite(ledPin, HIGH);
      Serial.println("LED ON");
    } else {
      digitalWrite(ledPin, LOW);
      Serial.println("LED OFF");
    }

  } else if (sensorName == "RGB") {
    // "255000000" → R=255, G=000, B=000
    if (sensorValue.length() >= 9) {
      int r = sensorValue.substring(0, 3).toInt();
      int g = sensorValue.substring(3, 6).toInt();
      int b = sensorValue.substring(6, 9).toInt();
      analogWrite(rLedPin, r);
      analogWrite(gLedPin, g);
      analogWrite(bLedPin, b);
      Serial.println("RGB → R:" + String(r) + " G:" + String(g) + " B:" + String(b));
    }

  } else if (sensorName == "GET") {
    String response = GetResponse(sensorValue);
    Serial3.print(response);
    Serial.println("응답 전송: " + response);
  }
  // ===== [수정 구간 끝] =====
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  analogWriteRange(1023);
  pinMode(ledPin, OUTPUT);  digitalWrite(ledPin, LOW);
  pinMode(rLedPin, OUTPUT); analogWrite(rLedPin, 0);
  pinMode(gLedPin, OUTPUT); analogWrite(gLedPin, 0);
  pinMode(bLedPin, OUTPUT); analogWrite(bLedPin, 0);
  Serial.println("HC-06 BT 대기 중 (@CMD#VAL! 프레임)");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial3.available()) {
    // '!' 까지 읽기 (느낌표는 버려짐)
    frameStr = Serial3.readStringUntil('!');
    frameStr.trim();
    Serial.println("수신 프레임: " + frameStr);
    FrameAnalysis(frameStr);
  }
}

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define RxPin 12 // [수정] D6
#define TxPin 13 // [수정] D7
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <SoftwareSerial.h>
#ifndef RxPin
#define RxPin 12 // D6
#endif
#ifndef TxPin
#define TxPin 13 // D7
#endif
SoftwareSerial Serial3(RxPin, TxPin);


// ===== [시험 수정 구간] =====
#define BT_BAUD   38400  // 과제 13주: 57600으로 변경
#define ledPin      14   // D5 — 외부 LED
#define rLedPin      5   // D1 — R
#define gLedPin      4   // D2 — G
#define bLedPin      0   // D3 — B
// ===== [수정 구간 끝] =====


String frameStr = "";

// TMP36 온도 측정 → "@TMP#값!" 문자열 반환
String GetResponse(String sensorName) {
  if (sensorName == "TMP") {
    int   raw     = analogRead(A0);
    float voltage = raw * 3.3 / 1023.0;
    float tempC   = (voltage - 0.5) * 100.0;
    return "@TMP#" + String(tempC, 1) + "!";
  }
  return "@ERR#UNKNOWN!";
}

// "@CMD#VAL" 프레임 분석 및 처리
void FrameAnalysis(String frame) {
  // 프레임 시작 확인
  if (frame.indexOf('@') != 0) {
    Serial.println("프레임 오류: " + frame);
    return;
  }

  int atIdx  = frame.indexOf('@');
  int hashIdx = frame.indexOf('#');
  if (atIdx < 0 || hashIdx < 0 || hashIdx <= atIdx) {
    Serial.println("파싱 오류: " + frame);
    return;
  }

  String sensorName  = frame.substring(atIdx + 1, hashIdx);
  String sensorValue = frame.substring(hashIdx + 1);

  Serial.println("CMD=" + sensorName + "  VAL=" + sensorValue);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (sensorName == "LED") {
    if (sensorValue == "1") {
      digitalWrite(ledPin, HIGH);
      Serial.println("LED ON");
    } else {
      digitalWrite(ledPin, LOW);
      Serial.println("LED OFF");
    }

  } else if (sensorName == "RGB") {
    // "255000000" → R=255, G=000, B=000
    if (sensorValue.length() >= 9) {
      int r = sensorValue.substring(0, 3).toInt();
      int g = sensorValue.substring(3, 6).toInt();
      int b = sensorValue.substring(6, 9).toInt();
      analogWrite(rLedPin, r);
      analogWrite(gLedPin, g);
      analogWrite(bLedPin, b);
      Serial.println("RGB → R:" + String(r) + " G:" + String(g) + " B:" + String(b));
    }

  } else if (sensorName == "GET") {
    String response = GetResponse(sensorValue);
    Serial3.print(response);
    Serial.println("응답 전송: " + response);
  }
  // ===== [수정 구간 끝] =====
}

void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  analogWriteRange(1023);
  pinMode(ledPin, OUTPUT);  digitalWrite(ledPin, LOW);
  pinMode(rLedPin, OUTPUT); analogWrite(rLedPin, 0);
  pinMode(gLedPin, OUTPUT); analogWrite(gLedPin, 0);
  pinMode(bLedPin, OUTPUT); analogWrite(bLedPin, 0);
  Serial.println("HC-06 BT 대기 중 (@CMD#VAL! 프레임)");
}

void loop() {
  if (Serial3.available()) {
    // '!' 까지 읽기 (느낌표는 버려짐)
    frameStr = Serial3.readStringUntil('!');
    frameStr.trim();
    Serial.println("수신 프레임: " + frameStr);
    FrameAnalysis(frameStr);
  }
}

*/
