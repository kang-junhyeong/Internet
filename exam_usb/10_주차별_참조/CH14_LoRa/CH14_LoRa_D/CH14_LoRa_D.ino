// CH14_LoRa_D.ino — [패턴 D: 양방향 엔드노드 (DHT+LED, B 보드 역할)]
// 사용법: LoRa_Common.ino 를 이 폴더에 복사 → 폴더째 Arduino IDE로 열기 → 업로드
//         (단독 사용: 맨 아래 [전체 코드] 주석 참조)
// 쌍: 명령 전송 측에 CH14_LoRa_E.ino (패턴 E) 업로드
// 시리얼: 115200
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈, DHT22 센서 (D7/GPIO13), 온보드 LED (D4/GPIO2)
// 라이브러리: SoftwareSerial (공통), DHT
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14), DHT22=D7(GPIO13), LED=D4(GPIO2)
//
// 원본: CH14_LoRa.ino 패턴 D
// 수정할 곳: [시험 수정 구간] 검색 — 명령 문자열, DHT 핀, 응답 형식
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// [주의] 온보드 LED D4(GPIO2) 부논리 — LOW=켜짐, HIGH=꺼짐
//        외부 LED는 D7(GPIO13) 권장 (D5=LoRa TxPin, 충돌 금지)
//
// === 공통(LoRa_Common.ino) 위에 추가되는 코드 ===
// [추가 INCLUDE]  #include "DHT.h"
// [추가 GLOBAL]   DHT dht(13, DHT22)
// [추가 FUNCTION] 없음
// (MY_ADDRESS=115, PEER_ADDRESS=116 — LoRa_Common.ino 의 [시험 수정 구간] 에서 수정)

#include "DHT.h"

DHT dht(13, DHT22);   // D7(GPIO13). [수정] DHT11 쓰면 DHT11 / 핀 변경 시 GPIO 번호로

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa_Common.ino 의 함수 호출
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
// [전체 코드 — LoRa_Common.ino 없이 단독 사용 시 이 블록을 별도 .ino 파일로 저장]
// ================================================================
/*
// CH14_LoRa_D_STANDALONE.ino — 패턴 D 단독 완성 코드
// 시리얼: 115200 / 부품: RYLR896, DHT22, LED / 핀: D6(GPIO12)←LoRa TXD, D5(GPIO14)→LoRa RXD

#include <SoftwareSerial.h>
#include "DHT.h"

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115
#define PEER_ADDRESS 116
#define NETWORK_ID   6
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

DHT dht(13, DHT22);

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

void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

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

void setup() {
  Serial.begin(115200);
  loraSetup();
  dht.begin();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("DHT22 test!");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() == 0) return;
  Serial.println("Rx Data (Payload) : " + rx);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (rx == "DHT") {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { Serial.println("DHT 센서 읽기 실패 !"); return; }
    String msg = "<Temperature: " + String(t) + " / Humidity: " + String(h) + ">";
    loraSend(PEER_ADDRESS, msg);
  } else if (rx == "LED ON") {
    digitalWrite(LED_BUILTIN, LOW);
  } else if (rx == "LED OFF") {
    digitalWrite(LED_BUILTIN, HIGH);
  }
  // ===== [수정 구간 끝] =====
}
*/
