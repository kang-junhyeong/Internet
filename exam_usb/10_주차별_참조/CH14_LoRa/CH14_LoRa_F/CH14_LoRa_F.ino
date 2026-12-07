// CH14_LoRa_F.ino — [패턴 F: 계산기 A (식 전송·결과 출력)]
// 사용법: LoRa_Common.ino 를 이 폴더에 복사 → 폴더째 Arduino IDE로 열기 → 업로드
//         (단독 사용: 맨 아래 [전체 코드] 주석 참조)
// 쌍: 계산 처리 측에 CH14_LoRa_G.ino (패턴 G) 업로드
// 시리얼: 115200
// 모니터 줄끝: "새 줄" 권장
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈
// 입력 예시: 12+34 / -3*-2 / 7/2 / 10-5
// 예상 출력: 결과: 12+34 = 46 / 오류: DIV0
//
// 원본: CH14_LoRa.ino 패턴 F
// 수정할 곳: [시험 수정 구간] 검색 — REPLY_TIMEOUT, 응답 접두사
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// === 공통(LoRa_Common.ino) 위에 추가되는 코드 ===
// [추가 GLOBAL]   REPLY_TIMEOUT, lastExpr, waiting, sendTime
// [추가 FUNCTION] 없음
// (MY_ADDRESS=116, PEER_ADDRESS=115 — LoRa_Common.ino 의 [시험 수정 구간] 에서 수정)

// ===== [시험 수정 구간: 타임아웃] =====
const unsigned long REPLY_TIMEOUT = 3000;  // [수정] 응답 대기 시간(ms). 기본 3초.
// ===== [수정 구간 끝] =====

String lastExpr = "";
bool waiting = false;
unsigned long sendTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa_Common.ino 의 함수 호출
  Serial.println("계산식 입력 (예: 12+34, -3*-2, 7/2)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    waiting = false;
    // ===== [시험 수정 구간: 응답 파싱] =====
    if (rx.startsWith("RES=")) Serial.println("결과: " + lastExpr + " = " + rx.substring(4));
    else if (rx.startsWith("ERR=")) Serial.println("오류: " + rx.substring(4));
    // [수정 예시] 프레임 "@RES#결과!":
    //   if (rx.startsWith("@RES#")) {
    //     String res = rx.substring(rx.indexOf('#')+1, rx.length()-1);
    //     Serial.println("결과: " + lastExpr + " = " + res);
    //   }
    // ===== [수정 구간 끝] =====
  }
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      lastExpr = expr;
      loraSend(PEER_ADDRESS, expr);
      waiting = true;
      sendTime = millis();
    }
  }
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] 응답 없음 (" + String(REPLY_TIMEOUT) + "ms)");
  }
}

// ================================================================
// [전체 코드 — LoRa_Common.ino 없이 단독 사용 시 이 블록을 별도 .ino 파일로 저장]
// ================================================================
/*
// CH14_LoRa_F_STANDALONE.ino — 패턴 F 단독 완성 코드
// 시리얼: 115200 / 부품: RYLR896 / 핀: D6(GPIO12)←LoRa TXD, D5(GPIO14)→LoRa RXD

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116
#define PEER_ADDRESS 115
#define NETWORK_ID   6
const unsigned long REPLY_TIMEOUT = 3000;  // [수정] 응답 대기 시간(ms)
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

String lastExpr = "";
bool waiting = false;
unsigned long sendTime = 0;

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산식 입력 (예: 12+34, -3*-2, 7/2)");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
    waiting = false;
    // ===== [시험 수정 구간: 응답 파싱] =====
    if (rx.startsWith("RES=")) Serial.println("결과: " + lastExpr + " = " + rx.substring(4));
    else if (rx.startsWith("ERR=")) Serial.println("오류: " + rx.substring(4));
    // ===== [수정 구간 끝] =====
  }
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      lastExpr = expr;
      loraSend(PEER_ADDRESS, expr);
      waiting = true;
      sendTime = millis();
    }
  }
  if (waiting && millis() - sendTime > REPLY_TIMEOUT) {
    waiting = false;
    Serial.println("[타임아웃] 응답 없음 (" + String(REPLY_TIMEOUT) + "ms)");
  }
}
*/
