// ============================================================
// [파일명] CH14_LoRa_N_A.ino
// [역할] 게이트웨이: 계산식 LoRa 전송 (엔드노드 N_B가 계산 후 LCD 표시)
// [키워드] LoRa, 계산기, 수식 전송, LCD 출력 없음
// [동작] 시리얼 모니터 입력 → LoRa 전송
// [용도 구분]
//   계산 결과를 게이트웨이 시리얼 출력 → F + G 사용
//   계산 결과를 엔드노드 LCD 표시 → N_A + N_B 사용  ← 이 패턴
//   양쪽 출력 → N_A + N_B (ENABLE_REPLY=1)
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
// 송신 메시지 변경    → loraSend() 인자
// 수신 처리 변경      → loraReceive() 반환값 처리 부분 (주석 해제)
// [검증 상태] 코드 검토 완료 / 컴파일 성공 / 실제 하드웨어 검증 필요
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 게이트웨이 주소
#define PEER_ADDRESS 115    // [수정] 엔드노드 주소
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


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산식 입력 (예: 12+34, 7/2, -3*-2, 8/0)");
  Serial.println("엔드노드 LCD에 결과 표시. 상대: N_B (주소 " + String(PEER_ADDRESS) + ")");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    // ===== [시험 수정 구간: 입력 처리] =====
    expr.trim();
    if (expr.length() > 0) {
      loraSend(PEER_ADDRESS, expr);
    }
    // ===== [수정 구간 끝] =====
  }

  // ENABLE_REPLY=1인 N_B와 쌍을 이루면 아래 주석 해제
  // String rx = loraReceive();
  // if (rx.length() > 0) Serial.println("[응답] " + rx);
}
