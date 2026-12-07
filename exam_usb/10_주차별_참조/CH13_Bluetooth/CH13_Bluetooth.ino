// ============================================================
// CH13_Bluetooth — 통합 원본 참조 (기존 패턴 로직 보존)
// 실기: 아래 독립 패턴 폴더를 먼저 열기.
// A: Bluetooth, @CMD#VAL!, LED, RGB, TMP → CH13_Bluetooth_A/CH13_Bluetooth_A.ino
// B: Bluetooth, !CMD@VAL#, 과제13 → CH13_Bluetooth_B/CH13_Bluetooth_B.ino
// C: Bluetooth, AT, HC-06 설정 → CH13_Bluetooth_C/CH13_Bluetooth_C.ino
// 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
// ============================================================

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin       12   // D6 (GPIO12) ← HC-06 TXD
#define TxPin       13   // D7 (GPIO13) → HC-06 RXD
#define BT_BAUD   38400  // 과제 13주: 57600으로 변경
#define ledPin      14   // D5 — 외부 LED
// [주의] BT 사용 시 D6/D7이 HC-06용. LoRa 없을 때만 사용 가능
#define rLedPin     13   // D7 — R  [주의] HC-06 TxPin과 충돌(D7 겹침), LoRa 없을 때만
#define gLedPin     15   // D8 — G
#define bLedPin     16   // D0 — B
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);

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


// ================================================================
// 패턴 B (비활성)
// 용도: !CMD@VAL# 프레임 (과제 13주 형식)
//       LED ON/OFF, RGB, GET TMP 처리
// 부품: HC-06 D6/D7, 외부LED D5, RGB R=D7 G=D8 B=D0, TMP36 A0
// 시리얼: 115200  / BT: 57600 (과제 기준)
// ================================================================
/*
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin     12     // D6 — HC-06 TXD
#define TxPin     13     // D7 — HC-06 RXD
#define BT_BAUD 57600    // 과제 13주 기준
#define ledPin    14     // D5 — 외부 LED
// [주의] BT TxPin=D7(GPIO13)과 RGB R=D7 충돌. BT+RGB 동시 사용 불가
#define rLedPin   13     // D7 — R  (BT TxPin과 겹침 — BT 없이 사용할 때만)
#define gLedPin   15     // D8 — G
#define bLedPin   16     // D0 — B
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);
String frameStr = "";

void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  analogWriteRange(1023);
  pinMode(ledPin, OUTPUT);  digitalWrite(ledPin, LOW);
  pinMode(rLedPin, OUTPUT); analogWrite(rLedPin, 0);
  pinMode(gLedPin, OUTPUT); analogWrite(gLedPin, 0);
  pinMode(bLedPin, OUTPUT); analogWrite(bLedPin, 0);
  Serial.println("HC-06 BT 대기 중 (!CMD@VAL# 프레임)");
}

void loop() {
  if (Serial3.available()) {
    // '#' 까지 읽기 (샵은 버려짐)
    frameStr = Serial3.readStringUntil('#');
    frameStr.trim();
    Serial.println("수신 프레임: " + frameStr);

    // !CMD@VAL 파싱
    if (frameStr.indexOf('!') != 0) {
      Serial.println("프레임 오류");
      return;
    }
    int bangIdx = frameStr.indexOf('!');
    int atIdx   = frameStr.indexOf('@');
    if (atIdx < 0) { Serial.println("파싱 오류"); return; }

    String cmd = frameStr.substring(bangIdx + 1, atIdx);
    String val = frameStr.substring(atIdx + 1);
    Serial.println("CMD=" + cmd + "  VAL=" + val);

    // ===== [시험 수정 구간: 명령 처리] =====
    if (cmd == "LED") {
      if (val == "ON") {
        digitalWrite(ledPin, HIGH);
        Serial.println("LED ON");
      } else {
        digitalWrite(ledPin, LOW);
        Serial.println("LED OFF");
      }

    } else if (cmd == "RGB") {
      // "255000000" → R=255, G=000, B=000
      if (val.length() >= 9) {
        int r = val.substring(0, 3).toInt();
        int g = val.substring(3, 6).toInt();
        int b = val.substring(6, 9).toInt();
        analogWrite(rLedPin, r);
        analogWrite(gLedPin, g);
        analogWrite(bLedPin, b);
        Serial.println("RGB → R:" + String(r) + " G:" + String(g) + " B:" + String(b));
      }

    } else if (cmd == "GET") {
      if (val == "TMP") {
        int   raw     = analogRead(A0);
        float voltage = raw * 3.3 / 1023.0;
        float tempC   = (voltage - 0.5) * 100.0;
        // 응답도 과제 형식 !TMP@값# 으로 회신
        String resp = "!TMP@" + String(tempC, 1) + "#";
        Serial3.print(resp);
        Serial.println("응답 전송: " + resp);
      }
    }
    // ===== [수정 구간 끝] =====
  }
}
*/


// ================================================================
// 패턴 C (비활성)
// 용도: BT AT 명령 터미널 — 시리얼 모니터 ↔ HC-06 중계
//       HC-06 설정 변경 시 사용 (전원 넣을 때 연결 없는 상태여야 함)
// 시리얼: 38400 (HC-06 기본값 9600 또는 현재 설정 속도로 맞출 것)
//
// AT 명령 주요 목록:
//   AT              → OK (통신 확인)
//   AT+NAME=NODEMCU → 이름 변경
//   AT+BAUD8        → 115200 bps로 변경
//                     (1=1200 2=2400 3=4800 4=9600 5=19200
//                      6=38400 7=57600 8=115200 9=230400)
//   AT+PIN=1234     → 페어링 비밀번호 변경
//   AT+VERSION      → 펌웨어 버전 확인
//
// 주의: AT 명령은 연결(pairing)이 없는 상태에서만 작동.
//       줄끝 설정: "No line ending" (HC-06은 \r\n 불필요)
// ================================================================
/*
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin     12     // D6
#define TxPin     13     // D7
#define BT_BAUD 38400    // 현재 HC-06 설정 속도에 맞출 것 (기본 9600)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);

void setup() {
  Serial.begin(115200);
  Serial3.begin(BT_BAUD);
  Serial.println("HC-06 AT 터미널. 줄끝: No line ending");
  Serial.println("예) AT  AT+NAME=NODEMCU  AT+BAUD6");
}

void loop() {
  if (Serial3.available()) {           // HC-06 → 모니터
    Serial.write(Serial3.read());
  }
  if (Serial.available()) {            // 모니터 → HC-06
    String cmd = "";
    while (Serial.available()) cmd += (char)Serial.read();
    Serial3.print(cmd);
  }
}
*/
