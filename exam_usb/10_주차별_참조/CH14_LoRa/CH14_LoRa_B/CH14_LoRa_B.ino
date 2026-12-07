// CH14_LoRa_B.ino — [패턴 B: 주기 송신 엔드노드 (단방향 송신)]
// 사용법: LoRa_Common.ino 를 이 폴더에 복사 → 폴더째 Arduino IDE로 열기 → 업로드
//         (단독 사용: 맨 아래 [전체 코드] 주석 참조)
// 쌍: 수신 측에 CH14_LoRa_C.ino (패턴 C) 업로드
// 시리얼: 115200
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈
// 핀: RxPin=D6(GPIO12), TxPin=D5(GPIO14)
//
// 원본: CH14_LoRa.ino 패턴 B
// 수정할 곳: [시험 수정 구간] 검색 — interval, 메시지 내용, MY_ADDRESS, PEER_ADDRESS
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// === 공통(LoRa_Common.ino) 위에 추가되는 코드 ===
// [추가 GLOBAL]   unsigned long interval, int value, unsigned long lastTime
// [추가 FUNCTION] 없음

// ===== [시험 수정 구간: 주기·주소] =====
// MY_ADDRESS / PEER_ADDRESS / NETWORK_ID 는 LoRa_Common.ino 의 [시험 수정 구간] 에서 수정
// (기본값: MY_ADDRESS=115, PEER_ADDRESS=116, NETWORK_ID=6)
unsigned long interval = 2000;    // [수정] 전송 주기(ms). 2000=2초, 5000=5초
// ===== [수정 구간 끝] =====

int value = 0;
unsigned long lastTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa_Common.ino 의 함수 호출
}

void loop() {
  if (millis() - lastTime > interval) {
    lastTime = millis();
    value++;
    // ===== [시험 수정 구간: 메시지 내용] =====
    String message = "Welcome to Koreatech " + String(value);
    // [수정 예시] DHT 온도 전송: message = "TEMP:" + String(dht.readTemperature(),1)
    // [수정 예시] 카운트만: message = String(value)
    // ===== [수정 구간 끝] =====
    loraSend(PEER_ADDRESS, message);
  }
}

// ================================================================
// [전체 코드 — LoRa_Common.ino 없이 단독 사용 시 이 블록을 별도 .ino 파일로 저장]
// ================================================================
/*
// CH14_LoRa_B_STANDALONE.ino — 패턴 B 단독 완성 코드
// 시리얼: 115200 / 부품: RYLR896 / 핀: D6(GPIO12)←LoRa TXD, D5(GPIO14)→LoRa RXD

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115
#define PEER_ADDRESS 116
#define NETWORK_ID   6
unsigned long interval = 2000;    // [수정] 전송 주기(ms)
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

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

int value = 0;
unsigned long lastTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();
}

void loop() {
  if (millis() - lastTime > interval) {
    lastTime = millis();
    value++;
    // ===== [시험 수정 구간: 메시지 내용] =====
    String message = "Welcome to Koreatech " + String(value);
    // [수정 예시] DHT 온도 전송: message = "TEMP:" + String(dht.readTemperature(),1)
    // [수정 예시] 카운트만: message = String(value)
    // ===== [수정 구간 끝] =====
    loraSend(PEER_ADDRESS, message);
  }
}
*/
