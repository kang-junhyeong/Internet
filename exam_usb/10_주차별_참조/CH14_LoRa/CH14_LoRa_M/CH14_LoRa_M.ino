// ============================================================
// [파일명] CH14_LoRa_M.ino
// [역할] 송신 후 ACK를 기다리고 없으면 재전송
// [키워드] LoRa, ACK, 재전송, 타임아웃
// [동작] 입력 → sendWithAck → 재전송/결과
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// ACK 대기 시간 변경  → ACK_TIMEOUT 변수
// 재전송 횟수 변경    → MAX_RETRY 변수
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 115    // [수정] 상대방 보드의 LoRa 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
const unsigned long ACK_TIMEOUT = 3000;  // [수정] ACK 대기 시간 (ms)
const int MAX_RETRY = 1;                  // [수정] 최대 재전송 횟수
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
int seq = 0;


// ===== [3. FUNCTION — LoRa 공통, 수정 불필요] =====

// [공통] AT 명령 전송 후 timeout(ms) 동안 응답 수집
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

// [공통] LoRa 초기 설정 — AT 명령 순서 고정, 수정 금지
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

// [공통] 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// [공통] +RCV 수신 → payload 반환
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

String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

bool sendWithAck(int n, String text) {
  String msg = makeFrame("MSG", String(n) + ":" + text);  // @MSG#n:text!
  String ack = makeFrame("ACK", String(n));               // 기다릴 @ACK#n!
  for (int attempt = 0; attempt <= MAX_RETRY; attempt++) {
    if (attempt > 0) Serial.println("[재전송 " + String(attempt) + "회] #" + String(n));
    unsigned long t0 = millis();
    loraSend(PEER_ADDRESS, msg);
    while (millis() - t0 < ACK_TIMEOUT) {
      String rx = loraReceive();
      if (rx == ack) {
        Serial.println("[ACK 수신] #" + String(n) + " (" + String(millis()-t0) + " ms)");
        return true;
      }
      delay(1);   // 와치독 방지
    }
    Serial.println("[타임아웃] #" + String(n) + " ACK 없음");
  }
  Serial.println("[전송 실패] #" + String(n));
  return false;
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    String text = Serial.readStringUntil('\n');
    text.trim();
    if (text.length() > 0) {
      seq++;
      sendWithAck(seq, text);
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}
