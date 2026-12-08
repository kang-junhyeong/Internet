// ============================================================
// [파일명] CH14_LoRa_K.ino
// [역할] 프레임 수신 후 LED/ECHO 처리 및 응답 (엔드노드)
// [키워드] LoRa, 프레임, !CMD@VAL#, 명령 처리
// [동작] 수신 → parseFrame → handleCommand → makeFrame/송신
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
// 프레임 형식 변경    → FRAME_START, FRAME_SEP, FRAME_END (J와 반드시 동일하게)
// 명령어/포맷 변경    → handleCommand() 내 if/else 조건
// ============================================================

// ===== [1. INCLUDE] =====
#include <SoftwareSerial.h>


// ===== [2. GLOBAL — 수정 구간] =====
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115    // [수정] 이 보드의 LoRa 주소
#define PEER_ADDRESS 116    // [수정] 상대방 보드의 LoRa 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#define FRAME_START  '!'     // [수정] 과제13 프레임 시작 (J와 같게)
#define FRAME_SEP    '@'     // [수정] 명령/값 구분
#define FRAME_END    '#'     // [수정] 프레임 끝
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
// [예시] "+RCV=116,9,!LED@1#,-45,8" → "!LED@1#"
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

bool parseFrame(String f) {
  int last = f.length() - 1;
  if (f.length() < 4) return false;
  if (f.charAt(0) != FRAME_START) return false;
  if (f.charAt(last) != FRAME_END) return false;
  int sep = f.indexOf(FRAME_SEP);
  if (sep < 2 || sep >= last - 1) return false;
  frameCmd = f.substring(1, sep);
  frameVal = f.substring(sep + 1, last);
  return true;
}

// ===== [시험 수정 구간: 명령 처리] =====
// [수정] 아래 handleCommand() 에 필요한 명령을 추가·수정
String handleCommand(String cmd, String val) {
  cmd.toUpperCase();

  if (cmd == "LED") {
    // [수정] 명령 "LED", 값 "1" 또는 "ON" → 온보드 LED 켜기
    if (val == "1" || val.equalsIgnoreCase("ON"))  { digitalWrite(LED_BUILTIN, LOW);  return makeFrame("LED","ON");  }
    if (val == "0" || val.equalsIgnoreCase("OFF")) { digitalWrite(LED_BUILTIN, HIGH); return makeFrame("LED","OFF"); }
    return makeFrame("ERR","VAL");
  }
  if (cmd == "ECHO") {
    return makeFrame("ECHO", val);   // [수정] 에코: 받은 값 그대로 반환
  }
  // [추가 예시] TEMP 명령 (DHT22 필요 — 선언부에 DHT 추가 필수):
  // if (cmd == "TEMP") {
  //   float t = dht.readTemperature();
  //   if (isnan(t)) return makeFrame("ERR","DHT");
  //   return makeFrame("TEMP", String(t, 1));
  // }
  return makeFrame("ERR","CMD");     // [유지 권장] 모르는 명령 → ERR 회신
}
// ===== [수정 구간 끝] =====


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);   // [유지 권장] 시작 시 LED 꺼짐 (부논리)
  loraSetup();
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive(); // 수신 메시지 ("" 이면 없음)
  if (rx.length() == 0) return;
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");

  String reply;
  if (!parseFrame(rx)) {
    Serial.println("  [프레임 오류]");
    reply = makeFrame("ERR","FRAME");
  } else {
    Serial.println("  명령=" + frameCmd + ", 값=" + frameVal);
    reply = handleCommand(frameCmd, frameVal);
  }
  loraSend(PEER_ADDRESS, reply);
}
