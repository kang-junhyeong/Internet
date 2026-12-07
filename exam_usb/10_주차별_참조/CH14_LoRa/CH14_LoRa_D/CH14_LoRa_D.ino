// ============================================================
// CH14 / 패턴 D — DHT 명령이면 온습도 회신, LED 명령이면 제어
// [키워드] LoRa, 요청 응답, DHT, LED
// [동작] 수신 → 명령 비교 → 측정/LED → 필요 시 응답
// [배선] LoRa TXD D6 RXD D5 3V3/GND; DHT22 D4; 온보드 LED
// [물리적 배선 — LoRa RYLR896]
// 모듈 기판 핀 레이블 기준 (안테나 반대쪽에 핀 배치):
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
//   NC   → 연결 안 함
// 보드 A(게이트웨이)·B(엔드노드) 모두 동일하게 연결
// [물리적 배선 — DHT22 단품 4핀]
// 격자무늬 센서 면이 나를 바라보도록 세울 때, 왼쪽부터:
//   1번(VCC)  → 3.3V + 10kΩ 풀업 저항(VCC↔DATA 사이)
//   2번(DATA) → D4(GPIO2)
//   3번(NC)   → 연결 안 함
//   4번(GND)  → GND
// 모듈형(3핀)이면: 모듈 레이블(VCC / DATA / GND) 기준으로 연결
// [공통] LoRa_Common.h — 같은 폴더에 포함됨. 헤더와 함께 열기; 패턴별 설정은 #include 앞에서 변경.
// [구성] INCLUDE: "LoRa_Common.h", "DHT.h"
// GLOBAL: DHT 객체; 주소 3개
// FUNCTION: 추가 없음
// SETUP: Serial.begin; loraSetup; dht.begin; LED pinMode/초기값
// LOOP: 수신 후 rx=="DHT"면 측정/회신, rx=="LED ON/OFF"면 LED 제어.
// [수정] 온도만이면 h 제외; DHT22 2초 이상 측정 간격. LED_BUILTIN 부논리; 외부 LED는 DHT D7과 충돌 피하기. 상대 E.
// [선택/제외] 센서가 없으면 INCLUDE/DHT 객체/dht.begin/해당 if 분기 모두 제외. LED만 필요하면 나머지 유지.
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [2. GLOBAL] =====
#define MY_ADDRESS 115 // [수정] 내 주소
#define PEER_ADDRESS 116 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일

// ===== [1. INCLUDE] =====
#include "LoRa_Common.h"

#include "DHT.h"


// ===== [2. GLOBAL] =====
DHT dht(2, DHT22);    // D4(GPIO2) — 표준 배선. [수정] DHT11 쓰면 DHT11 / 핀 변경 시 GPIO 번호로


// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
  dht.begin();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // 부논리: HIGH=꺼짐
  Serial.println("DHT22 test!");
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("Rx Data (Payload) : " + rx);

  // ===== [시험 수정 구간: 명령 처리] =====
  // [수정] 명령 문자열(rx ==)과 처리 내용을 문제 조건에 맞게 변경
  if (rx == "DHT") {
    float t = dht.readTemperature();  // [수정] 습도만: dht.readHumidity()
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    // [수정 예시] 온도만: msg = String(t, 1)
    // [수정 예시] 프레임: msg = "@TEMP#" + String(t,1) + "!"
    String msg = "<Temperature: " + String(t) + " / Humidity: " + String(h) + ">";
    loraSend(PEER_ADDRESS, msg);
  } else if (rx == "LED ON") {        // [수정] 명령어 변경 가능
    digitalWrite(LED_BUILTIN, LOW);   // 부논리: LOW=켜짐
  } else if (rx == "LED OFF") {       // [수정] 명령어 변경 가능
    digitalWrite(LED_BUILTIN, HIGH);  // 부논리: HIGH=꺼짐
  }
  // ===== [수정 구간 끝] =====
}

// ================================================================

// ===== [전체 코드: 헤더 없이 별도 스케치로 사용할 때 이 블록만 복사] =====
/*
#define MY_ADDRESS 115 // [수정] 내 주소
#define PEER_ADDRESS 116 // [수정] 상대 주소
#define NETWORK_ID 6 // [수정] 두 보드 동일
// 공통 코드: 스케치 맨 위에 복사하거나 같은 폴더의 헤더로 사용. setup/loop 없음.
#include <Arduino.h>
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#ifndef MY_ADDRESS
#define MY_ADDRESS   115    // [수정] 이 보드 주소 (A=게이트웨이 보통 116, B=엔드노드 보통 115)
#endif
#ifndef PEER_ADDRESS
#define PEER_ADDRESS 116    // [수정] 상대방 주소
#endif
#ifndef NETWORK_ID
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#endif
// ===== [수정 구간 끝] =====

#ifndef RxPin
#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#endif
#ifndef TxPin
#define TxPin 14            // D5(GPIO14) → LoRa RXD
#endif
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

// AT 명령 전송 후 timeout(ms) 동안 응답 수집 (교수님 원본 — 수정 금지)
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) Serial.print(response);
  return response;
}

// LoRa 초기 설정 (AT 명령 순서 고정 — 수정 금지)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 수신 → payload 반환. 수신 없거나 +OK/+ERR이면 "" 반환
// 길이 필드 기반 → 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

#include "DHT.h"

DHT dht(2, DHT22);    // D4(GPIO2) — 표준 배선. [수정] DHT11 쓰면 DHT11 / 핀 변경 시 GPIO 번호로

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
  dht.begin();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // 부논리: HIGH=꺼짐
  Serial.println("DHT22 test!");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("Rx Data (Payload) : " + rx);

  // ===== [시험 수정 구간: 명령 처리] =====
  // [수정] 명령 문자열(rx ==)과 처리 내용을 문제 조건에 맞게 변경
  if (rx == "DHT") {
    float t = dht.readTemperature();  // [수정] 습도만: dht.readHumidity()
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    // [수정 예시] 온도만: msg = String(t, 1)
    // [수정 예시] 프레임: msg = "@TEMP#" + String(t,1) + "!"
    String msg = "<Temperature: " + String(t) + " / Humidity: " + String(h) + ">";
    loraSend(PEER_ADDRESS, msg);
  } else if (rx == "LED ON") {        // [수정] 명령어 변경 가능
    digitalWrite(LED_BUILTIN, LOW);   // 부논리: LOW=켜짐
  } else if (rx == "LED OFF") {       // [수정] 명령어 변경 가능
    digitalWrite(LED_BUILTIN, HIGH);  // 부논리: HIGH=꺼짐
  }
  // ===== [수정 구간 끝] =====
}

// ================================================================

*/
