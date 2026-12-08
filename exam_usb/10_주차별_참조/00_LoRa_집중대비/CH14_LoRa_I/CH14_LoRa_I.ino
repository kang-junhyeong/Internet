// ============================================================
// [파일명] CH14_LoRa_I.ino
// [역할] 터치 이벤트마다 카운트 전송, reset 입력 시 초기화 (게이트웨이 1184)
// [키워드] LoRa, 터치 카운트, reset, 전송
// [동작] 터치 에지 → 카운트 → 전송; reset 입력 → 초기화
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
// [배선 — 터치센서 모듈]
//   VCC → 3.3V
//   GND → GND
//   OUT → D4(GPIO2)
// 출력: 터치=HIGH, 비터치=LOW (모듈마다 다를 수 있음)
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// 터치 감지 조건 변경 → loop() 내 if 조건 (뗄 때/누를 때)
// 명령어/포맷 변경    → loop() 내 if(cmd == "reset") 조건
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184   // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 1183   // [수정] 상대방 보드의 LoRa 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#define TOUCH_PIN 2         // D4(GPIO2). [수정] 다른 핀으로 변경 시 GPIO 번호 사용
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

int count = 0;
bool lastTouch = false;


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
// [예시] "+RCV=1183,8,reset_ok,-45,8" → "reset_ok"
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
  pinMode(TOUCH_PIN, INPUT);   // 터치센서 자체 출력 → INPUT (INPUT_PULLUP 아님)
  loraSetup();                 // LoRa 공통 함수 호출
  Serial.println("터치하면 카운트 전송. 모니터에 reset 입력 가능.");
}


// ===== [5. LOOP] =====
void loop() {
  // 터치 상승 엣지 감지 (뗄 때 카운트)
  bool nowTouch = (digitalRead(TOUCH_PIN) == LOW);  // 터치 시 LOW (센서 사양 확인)
  // ===== [시험 수정 구간: 터치 감지 조건] =====
  if (!nowTouch && lastTouch) {   // [수정] 뗄 때 카운트. "누를 때"면: if (nowTouch && !lastTouch)
    count++;
    loraSend(PEER_ADDRESS, String(count));
    Serial.println("카운트: " + String(count));
  }
  // ===== [수정 구간 끝] =====
  lastTouch = nowTouch;

  // 모니터에서 reset 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    // ===== [시험 수정 구간: reset 명령] =====
    if (cmd == "reset") {        // [수정] reset 명령어 변경 가능. 패턴 H 의 rx == "reset" 과 일치시킬 것
      count = 0;
      loraSend(PEER_ADDRESS, "reset");
      Serial.println("reset 전송");
    }
    // ===== [수정 구간 끝] =====
  }

  // 엔드노드 응답 확인 (옵션)
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[응답] " + rx);
  delay(50);   // 터치 디바운스 최소화. 인터럽트 방식으로 대체 시 제거 가능
}
