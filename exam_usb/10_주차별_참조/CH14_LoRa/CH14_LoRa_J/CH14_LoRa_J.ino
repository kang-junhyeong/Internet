// ============================================================
// [파일명] CH14_LoRa_J.ino
// [역할] 프레임(@CMD#VAL!) 전송 후 응답 파싱 출력 (게이트웨이)
// [키워드] LoRa, 프레임, @CMD#VAL!, 명령 전송
// [동작] 입력 → makeFrame → 전송 → parseFrame → 출력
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
// 프레임 형식 변경    → FRAME_START, FRAME_SEP, FRAME_END (K와 반드시 동일하게)
// 전송 주기 변경      → RESP_TIMEOUT 변수
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116    // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 115    // [수정] 상대방 보드의 LoRa 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#define FRAME_START  '@'     // [수정] 프레임 시작 문자 (K와 같게)
#define FRAME_SEP    '#'     // [수정] 명령/값 구분 문자
#define FRAME_END    '!'     // [수정] 프레임 끝 문자
const unsigned long RESP_TIMEOUT = 3000;   // [수정] 응답 대기 시간 (ms)
// ===== [수정 구간 끝] =====

#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#define TxPin 14            // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

String frameCmd = "";
String frameVal = "";
unsigned long sendTime = 0;
bool waiting = false;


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
// [예시] "+RCV=115,8,@LED#ON!,-45,8" → "@LED#ON!"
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

// 명령과 값으로 프레임 만들기: makeFrame("LED","1") → "@LED#1!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 검사 + 분해. 올바르면 true, frameCmd/frameVal 채움
bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;                     // 최소 "@A#1!"
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("입력: LED 1 / PWM 512 / ECHO hi / 또는 @LED#1! 그대로");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      int sp = line.indexOf(' ');
      String out = line;
      // [수정] 공백 구분 입력을 자동으로 프레임으로 변환 ("LED 1" → "@LED#1!")
      if (line.charAt(0) != FRAME_START && sp > 0) {
        String v = line.substring(sp + 1);
        v.trim();
        out = makeFrame(line.substring(0, sp), v);
      }
      sendTime = millis(); waiting = true;
      loraSend(PEER_ADDRESS, out);
    }
  }
  String rx = loraReceive();
  if (rx.length() > 0) {
    waiting = false;
    Serial.println("[응답] " + rx);
    if (parseFrame(rx)) {
      if (frameCmd == "ERR") Serial.println("  [B 오류] " + frameVal);
      else Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    }
  }
  if (waiting && millis() - sendTime > RESP_TIMEOUT) {
    Serial.println("[타임아웃] " + String(RESP_TIMEOUT) + " ms 안에 응답 없음");
    waiting = false;
  }
}
