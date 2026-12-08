// ============================================================
// [파일명] CH14_LoRa_B.ino
// [역할] 2초마다 카운트 증가 후 상대에게 전송 (단방향 주기 송신)
// [키워드] LoRa, N초마다, 주기 전송, 카운트
// [동작] 시간 확인 → 카운트 증가 → 문자열 생성 → 송신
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
// 전송 주기 변경      → interval 변수
// 송신 메시지 변경    → loop() 내 message 생성 부분
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115    // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 116    // [수정] 상대방 보드의 LoRa 주소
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

// ===== [시험 수정 구간: 전송 주기] =====
unsigned long interval = 2000;    // [수정] 전송 주기(ms). 2000=2초, 5000=5초
// ===== [수정 구간 끝] =====

int value = 0;
unsigned long lastTime = 0;      // 마지막 송신 시각 (millis 기준)


// ===== [3. FUNCTION — LoRa 공통, 수정 불필요] =====

// [공통] AT 명령 전송 후 timeout(ms) 동안 응답 수집
// 입력: command(보낼 AT 명령), timeout(대기 시간ms), debug(시리얼 출력 여부)
// 반환: 모듈 응답 문자열
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);           // LoRa 모듈에 AT 명령 전송
  long int time = millis();         // 현재 시각 기록
  while ((time + timeout) > millis()) { // timeout(ms) 동안 반복
    while (Serial2.available()) {   // 모듈로부터 응답이 있으면
      char c = Serial2.read();      // 한 글자씩 읽기
      response += c;                // 응답 문자열에 누적
    }
  }
  if (debug) Serial.print(response); // debug=true면 시리얼 모니터에 출력
  return response;
}

// [공통] LoRa 초기 설정 — AT 명령 순서 고정, 수정 금지
// 호출: setup() 내에서 한 번 호출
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
// 입력: toAddr(상대 주소), msg(보낼 문자열)
// [예시] loraSend(116, "Hello") → "AT+SEND=116,5,Hello\r\n"
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// [공통] +RCV 수신 → payload 반환
// 반환: 수신된 데이터 문자열. 수신 없으면 ""
// [예시] "+RCV=115,5,Hello,-45,8" → "Hello"
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');           // 첫 번째 콤마 위치
  int c2  = rcvString.indexOf(',', c1 + 1);  // 두 번째 콤마 위치
  rxAddress = rcvString.substring(5, c1).toInt();         // 송신자 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();      // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len); // 실제 데이터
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
  // 현재 시각이 (마지막 송신 + 주기)보다 크면 전송
  if (millis() - lastTime > interval) {
    lastTime = millis();   // 타이머 초기화
    value++;
    // ===== [시험 수정 구간: 메시지 내용] =====
    String message = "Welcome to Koreatech " + String(value);
    // [수정 예시] DHT 온도 전송: message = "TEMP:" + String(dht.readTemperature(),1)
    // [수정 예시] 카운트만: message = String(value)
    // ===== [수정 구간 끝] =====
    loraSend(PEER_ADDRESS, message); // 상대방에게 메시지 전송
  }
}
