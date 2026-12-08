// ============================================================
// [파일명] CH14_LoRa_L.ino
// [역할] 인터럽트마다 카운트를 상대에 전송 (하드웨어 인터럽트)
// [키워드] LoRa, 하드웨어 인터럽트, 카운트
// [동작] ISR 카운트/플래그 → loop 송신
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
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// 인터럽트 핀 변경    → INT_PIN (파일 상단)
// 에지 방향 변경      → INT_MODE (FALLING/RISING/CHANGE)
// 디바운스 시간 변경  → DEBOUNCE_MS 변수
// 송신 메시지 변경    → loraSend() 인자
// [중요] ISR 안에서 Serial·delay·LoRa 송신 절대 금지
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 115    // [수정] 상대방 보드의 LoRa 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#define INT_PIN      D4      // [수정] 인터럽트 핀. D4=GPIO2. PIR이면 같은 핀 사용 가능
#define INT_MODE     FALLING // [수정] FALLING(터치 순간) / RISING(PIR, 뗄 때) / CHANGE
const unsigned long DEBOUNCE_MS = 200;   // [수정] 채터링 방지 최소 시간(ms)
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

volatile int intCount = 0;              // [필수] ISR과 loop 공유 → volatile 필수
volatile boolean intFlag = false;       // [필수] ISR → loop 알림 플래그
volatile unsigned long lastIntTime = 0; // [필수] 디바운스용 타임스탬프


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

// [필수] ISR: IRAM_ATTR 필수. ISR 안에서 Serial·delay·LoRa 송신 금지.
void IRAM_ATTR intOccur() {
  unsigned long now = millis();
  if (now - lastIntTime < DEBOUNCE_MS) return;  // 채터링 무시
  lastIntTime = now;
  intCount++;
  intFlag = true;   // loop 에 알림
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  pinMode(INT_PIN, INPUT);   // [수정] 버튼(→GND)이면 INPUT_PULLUP
  attachInterrupt(digitalPinToInterrupt(INT_PIN), intOccur, INT_MODE);
}


// ===== [5. LOOP] =====
void loop() {
  if (intFlag) {
    intFlag = false;           // 플래그 먼저 내리기 (새 인터럽트 놓치지 않음)
    int count = intCount;      // volatile 변수 복사
    Serial.println("[인터럽트] " + String(count) + "회");
    loraSend(PEER_ADDRESS, String(count));   // [수정] 메시지 형식 변경 가능
  }
  String rx = loraReceive();
  if (rx.length() > 0) Serial.println("[수신] " + rx);
}
