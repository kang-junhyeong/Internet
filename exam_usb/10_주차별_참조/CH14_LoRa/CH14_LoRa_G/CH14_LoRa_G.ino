// CH14_LoRa_G.ino — [패턴 G: 계산기 B (계산 처리·결과 회신)]
// 원본: CH14_LoRa.ino 패턴 G
// 활성화 방법: 이 파일 그대로 열어서 업로드
// 수정할 곳: [시험 수정 구간] 검색 — 응답 형식(reply)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
//
// 용도: A(패턴 F)에서 온 "12+34" 파싱·계산 → "RES=46" 또는 "ERR=DIV0" 회신
//       식 전송 측에는 CH14_LoRa_F.ino (패턴 F) 업로드
// 시리얼 속도: 115200
// 인터넷 의존: 없음
// 부품: RYLR896 LoRa 모듈
// 입력 예시: (LoRa로 수신) "12+34" / "-3*-2" / "7/2" / "5/0"
// 예상 출력: "RES=46" 전송 / "ERR=DIV0" 전송
//
// ============================================================
// [기능 조립 가이드: 계산기 B]
// 시험 키워드: "계산기 B 보드", "식 파싱", "사칙연산", "0 나누기 오류", "결과 회신"
//
// [수정 조건] 응답 형식("RES="/"ERR="), 소수점 자리수 String(r,2)
// [주의] findOperator(): 첫 문자가 '-' 이면 i=1에서 탐색 — 음수 처리
//        0으로 나누기: b==0 판별 후 calcError="DIV0" (필수)
// [결합] LCD 계산 결과 표시:
//   lcd.clear(); lcd.setCursor(0,0); lcd.print(calcText.substring(0,16));
// [결합] 프레임 형식:
//   reply = (calcError=="") ? "@RES#"+result+"!" : "@ERR#"+calcError+"!"
// A 보드 역할: CH14_LoRa_F (식 전송·결과 출력, 게이트웨이 116)
// B 보드 역할: 이 보드 (계산 처리·결과 회신, 엔드노드 115)
// ============================================================

#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115    // [수정] 이 보드 주소 (B, 계산 엔드노드)
#define PEER_ADDRESS 116    // [수정] A 보드 주소
#define NETWORK_ID   6      // [수정] 두 보드 동일
// ===== [수정 구간 끝] =====

#define RxPin 12
#define TxPin 14
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;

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
  data.trim();
  return data;
}

// ----- 계산기 함수 -----
String calcError = "";
String calcText  = "";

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

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("계산 노드 B 대기 중");
}

void loop() {
  String rx = loraReceive();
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
