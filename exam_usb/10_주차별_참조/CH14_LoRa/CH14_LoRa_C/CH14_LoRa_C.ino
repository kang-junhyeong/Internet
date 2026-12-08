// ============================================================
// [파일명] CH14_LoRa_C.ino
// [역할] 수신 원문과 payload를 모니터에 표시 (단방향 수신)
// [키워드] LoRa, 단방향 수신, 출력
// [동작] 수신 → +RCV 확인 → 필드 분리 → 출력
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
// 보드 A(게이트웨이)·B(엔드노드) 모두 동일하게 연결
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// 수신 처리 변경      → loop() 내 Serial.println 부분 교체
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 115    // [수정] 상대방 보드의 LoRa 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;


// ===== [3. FUNCTION — LoRa 공통, 수정 불필요] =====

// [공통] AT 명령 전송 후 timeout(ms) 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);           // LoRa 모듈에 AT 명령 전송
  long int time = millis();         // 현재 시각 기록
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {   // 모듈로부터 응답이 있으면
      char c = Serial2.read();      // 한 글자씩 읽기
      response += c;                // 응답 문자열에 누적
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
// [예시] "+RCV=115,5,Hello,-45,8" → "Hello"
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


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial2.available()) {
    rcvString = Serial2.readStringUntil('\n');
    if (rcvString.startsWith("+RCV=")) {
      Serial.println("----------------------------");
      Serial.println("수신 데이터 스트링 : " + rcvString);
      Serial.println("수신 데이터 스트링 길이 : " + String(rcvString.length()));
      int c1 = rcvString.indexOf(",");
      int c2 = rcvString.indexOf(",", c1 + 1);
      int c3 = rcvString.indexOf(",", c2 + 1);
      String TxAddress  = rcvString.substring(rcvString.indexOf("=") + 1, c1);
      String dataLength = rcvString.substring(c1 + 1, c2);
      String rxData     = rcvString.substring(c2 + 1, c3);
      // ===== [시험 수정 구간: 수신 처리] =====
      // [수정] 아래 Serial.println을 lcd.print 등으로 교체
      rxData.trim();   // [권장] 개행 문자 제거 — trim() 없으면 비교 오류 가능
      Serial.println("송신자 주소 : " + TxAddress);
      Serial.println("Rx Data (Payload) : " + rxData);
      // [추가 예시] 조건별 처리: if (rxData.startsWith("TEMP:")) { ... }
      // ===== [수정 구간 끝] =====
      Serial.println("----------------------------");
    }
  }
}
