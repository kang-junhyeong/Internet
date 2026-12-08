// ============================================================
// [파일명] CH14_LoRa_G.ino
// [역할] B가 받은 수식을 계산 후 A에 회신 (계산기 엔드노드)
// [키워드] LoRa, 계산기, 사칙연산, 결과 회신
// [동작] 수신 → calculate → RES/ERR → 송신
// [배선 — LoRa RYLR896]
//   VDD  → 3.3V
//   RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
//   TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
//   GND  → GND
//   NRST → 연결 안 함
// [!] 엔드노드 LCD에 결과 표시 필요 시 → G 대신 N_B 사용
//
// [시험 조건 변경 → 수정 위치]
// LoRa 주소 변경      → MY_ADDRESS, PEER_ADDRESS (파일 상단)
// 네트워크 ID 변경    → NETWORK_ID (파일 상단)
// 명령어/포맷 변경    → loop() 내 reply 형식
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

String calcError = "";
String calcText  = "";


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

// ----- 계산기 함수 -----
bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

bool isNumber(String s) {
  if (s.length()==0) return false;
  int start=0;
  if (s.charAt(0)=='+' || s.charAt(0)=='-') start=1;
  int digits=0, dots=0;
  for (int i=start; i<(int)s.length(); i++) {
    char c=s.charAt(i);
    if (c>='0'&&c<='9') digits++;
    else if (c=='.') dots++;
    else return false;
  }
  return digits>0 && dots<=1;
}

// [주의] 첫 문자가 '-'이면 음수 부호 → i=1 에서 탐색
int findOperator(String e) {
  for (int i=1; i<(int)e.length(); i++) {
    char c=e.charAt(i);
    char p=e.charAt(i-1);
    if (isOp(c) && (p>='0'&&p<='9'||p=='.')) return i;
  }
  return -1;
}

String calculate(String expr) {
  calcError=""; calcText="";
  expr.trim();
  expr.replace(" ","");
  int opPos = findOperator(expr);
  if (opPos<0) { calcError="FORMAT"; return ""; }
  // [예시] expr = "12+34" → left="12", op='+', right="34"
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos+1);
  if (!isNumber(left)||!isNumber(right)) { calcError="FORMAT"; return ""; }
  double a=left.toDouble(), b=right.toDouble(), r=0;
  if (op=='+') r=a+b;
  else if (op=='-') r=a-b;
  else if (op=='*') r=a*b;
  else if (op=='/') {
    if (b==0) { calcError="DIV0"; return ""; }
    r=a/b;
  }
  bool asInt = (left.indexOf('.')<0) && (right.indexOf('.')<0);
  String res = (asInt && r==floor(r)) ? String((long)r) : String(r,2);
  calcText = left+" "+String(op)+" "+right+" = "+res;
  return res;
}
// ----- 계산기 함수 끝 -----


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  loraSetup();              // LoRa 공통 함수 호출
  Serial.println("계산 노드 B 대기 중");
}


// ===== [5. LOOP] =====
void loop() {
  String rx = loraReceive(); // 수신 메시지 ("" 이면 없음)
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx);
    String result = calculate(rx);
    // ===== [시험 수정 구간: 응답 형식] =====
    String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
    // [수정 예시] 프레임 형식:
    //   reply = (calcError=="") ? "@RES#"+result+"!" : "@ERR#"+calcError+"!"
    // ===== [수정 구간 끝] =====
    if (calcError=="") Serial.println("계산: " + calcText);
    loraSend(PEER_ADDRESS, reply);
  }
}
