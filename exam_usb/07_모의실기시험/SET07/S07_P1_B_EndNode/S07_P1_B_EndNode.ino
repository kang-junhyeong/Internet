/*
 * ==================================================================
 * 코드명   : S07_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET07 문제1 B 보드(계산측) [선배 전언 기반]
 * 구현 기능: A(116)에서 온 "@CALC#식!" 을 계산해 B 시리얼 모니터에 "계산: 12 + 34 = 46" 출력 후
 *            "@RES#46!" 또는 "@ERR#코드!" 회신. 정상 계산 횟수를 누적하고 "@HIST#?!" 요청에 "@CNT#n!" 회신.
 *            B 모니터에 "CLR" 입력 시 누적 횟수 0 (부가 기능)
 * 장/주차  : 14장 LoRa(13주) + 12·13장 프레임(@CMD#VAL!)
 * 출처     : 자체 설계 — LORA_PROTOCOL.md §3·§4, 교수님 original_code/CH14 sendData()/AT 설정 순서,
 *            계산 함수는 04_LoRa_집중대비/03_계산기/L03_02 의 calculate() 로직 재사용
 * 준비 부품: NodeMCU 1, RYLR896 1   (상대 보드: S07_P1_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 메시지   : A→B "@CALC#12+34!", "@HIST#?!"  /  B→A "@RES#46!", "@ERR#DIV0|FORMAT|OVF|CMD!", "@CNT#3!"
 * 입력 예시/예상 출력:
 *   [B 모니터 115]
 *   [수신] @CALC#12+34! (RSSI -40)
 *   계산: 12 + 34 = 46   (누적 1회)
 *   [송신] @RES#46!
 *   [수신] @CALC#7/0! (RSSI -40) → 오류: DIV0 (7/0) → [송신] @ERR#DIV0!
 *   [수신] @HIST#?! (RSSI -41)   → 누적 계산 횟수 요청 → 1 → [송신] @CNT#1!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, NETWORK_ID, 프레임 문자 / [명령 처리] → 명령 추가
 * 원본 대비: 해당 없음(자체 작성). LoRa 부분은 교재 실험 14-3 구조 유지.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'     // 프레임 시작 문자
#define FRAME_SEP    '#'     // 명령/값 구분 문자
#define FRAME_END    '!'     // 프레임 끝 문자
// ===== [수정 구간 끝] =====

#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 수정 불필요) =====
#include <SoftwareSerial.h>
SoftwareSerial Serial2(RxPin, TxPin);   // LoRa 모듈용 소프트웨어 시리얼 (교수님 객체명 Serial2)
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기. 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기: makeFrame("RES","46") → "@RES#46!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// [자체] 프레임 해석: "@CMD#VAL!" → frameCmd="CMD", frameVal="VAL" (형식이 틀리면 false)
String frameCmd = "";
String frameVal = "";
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== LoRa 공통 코드 블록 끝 =====

// ===== 계산기 함수 [자체] (L03_02 와 같은 로직) =====
#define CALC_LIMIT 1e15      // 결과 절댓값이 이 이상이면 OVF
String calcError = "";       // "" 정상 / "DIV0" / "FORMAT" / "OVF"
String calcText  = "";       // 사람이 읽는 계산 문장 예) "12 + 34 = 46"
int calcCount = 0;           // 정상 계산 누적 횟수 (HIST 응답값)

// 숫자 또는 소수점 글자인지
bool isDigitOrDot(char c) {
  return (c >= '0' && c <= '9') || c == '.';
}

// 사칙연산 기호인지
bool isOp(char c) {
  return c == '+' || c == '-' || c == '*' || c == '/';
}

// 숫자 형식 검사: [부호]숫자[.숫자]
bool isNumber(String s) {
  int len = s.length();
  if (len == 0) return false;
  int start = 0;
  if (s.charAt(0) == '+' || s.charAt(0) == '-') start = 1;
  int digits = 0, dots = 0;
  for (int i = start; i < len; i++) {
    char c = s.charAt(i);
    if (c >= '0' && c <= '9') digits++;
    else if (c == '.') dots++;
    else return false;
  }
  return (digits > 0 && dots <= 1);
}

// 결과 문자열: 두 수가 정수이고 결과도 정수면 "46", 아니면 소수 2자리 "3.50"
String formatNumber(double v, bool asInt) {
  if (v == 0) v = 0;                           // -0 → 0
  if (asInt && v == floor(v)) return String((long long)v);
  return String(v, 2);
}

// 연산자 위치: i=1부터, 바로 앞 글자가 숫자일 때만 연산자 ("-3*-2" → '*')
int findOperator(String e) {
  int len = e.length();
  for (int i = 1; i < len; i++) {
    if (isOp(e.charAt(i)) && isDigitOrDot(e.charAt(i - 1))) return i;
  }
  return -1;
}

// "a 연산자 b" 계산. 결과 문자열 반환, 오류면 "" + calcError
String calculate(String expr) {
  calcError = "";
  calcText = "";
  expr.replace(" ", "");                       // "12 + 34" → "12+34"
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  if (!isNumber(left) || !isNumber(right)) { calcError = "FORMAT"; return ""; }
  double a = left.toDouble();
  double b = right.toDouble();
  double r = 0;
  if (op == '+') r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  if (isnan(r) || fabs(r) >= CALC_LIMIT) { calcError = "OVF"; return ""; }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0) && (op != '/' || r == floor(r));
  String result = formatNumber(r, asInt);
  calcText = left + " " + String(op) + " " + right + " = " + result;
  return result;
}

void setup() {
  Serial.begin(115200);          // 시리얼 모니터 통신속도
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("계산 노드(B) 대기 중. (B 모니터 CLR = 누적 횟수 0)");
}

void loop() {
  // 1) A에서 온 프레임 처리
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);

  // 2) B 모니터 입력: CLR → 누적 횟수 초기화
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("CLR")) {
      calcCount = 0;
      Serial.println("누적 계산 횟수 초기화 → 0");
    } else if (cmd.length() > 0) {
      Serial.println("B 모니터 명령은 CLR 만 사용");
    }
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// A 프레임 처리: CALC → 계산 후 RES/ERR, HIST → CNT
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
  if (!parseFrame(rx)) {
    Serial.println("프레임 형식 오류 → 무시");
    return;
  }
  if (frameCmd == "CALC") {
    String result = calculate(frameVal);
    if (calcError == "") {
      calcCount++;
      Serial.println("계산: " + calcText + "   (누적 " + String(calcCount) + "회)");
      loraSend(PEER_ADDRESS, makeFrame("RES", result));
    } else {
      Serial.println("오류: " + calcError + " (" + frameVal + ")");
      loraSend(PEER_ADDRESS, makeFrame("ERR", calcError));
    }
  } else if (frameCmd == "HIST") {
    Serial.println("누적 계산 횟수 요청 → " + String(calcCount));
    loraSend(PEER_ADDRESS, makeFrame("CNT", String(calcCount)));
  } else {
    Serial.println("알 수 없는 명령: " + frameCmd);
    loraSend(PEER_ADDRESS, makeFrame("ERR", "CMD"));
  }
}
// ===== [명령 처리 끝] =====
