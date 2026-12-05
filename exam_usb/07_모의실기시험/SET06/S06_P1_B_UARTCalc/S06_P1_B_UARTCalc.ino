/*
 * ==================================================================
 * 코드명   : S06_P1_B_UARTCalc
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET06 문제 1 (B 보드 = 계산측)
 * 구현 기능: 유선 UART 계산기 B — A에서 온 "@CALC#식!" 을 계산해서 "@RES#값!" / "@ERR#코드!" 회신
 *            "@PING#0!" → "@PONG#0!" / 모르는 명령 → "@ERR#CMD!"
 *            B 모니터에 "계산: 12 + 34 = 46" 출력, 계산 성공 시 온보드 LED 0.2초 깜빡
 * 장/주차  : 12장 시리얼 통신(UART, SoftwareSerial) / 12주 + 1장 문자열
 * 출처     : 자체 작성 — SET06/PROBLEM.md, 프레임 @CMD#VAL! 교재 12·13장, 계산 함수는 04_LoRa_집중대비/03_계산기/L03_07 과 같은 로직
 * 준비 부품: NodeMCU 1   (상대 보드: S06_P1_A_UARTCalc)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : B D6(GPIO12, RX) ← A D7(TX) / B D7(GPIO13, TX) → A D6(RX) / GND 공통
 *            온보드 LED D4(GPIO2, LOW=켜짐)
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄" / 보드 간 링크 9600 bps
 * 입력 예시/예상 출력:
 *   [B 모니터] [수신] @CALC#12+34!  → 계산: 12 + 34 = 46 → [송신] @RES#46!
 *              [수신] @CALC#7/0!    → 계산 오류: DIV0    → [송신] @ERR#DIV0!
 *              [수신] @PING#0!      → [송신] @PONG#0!
 *   B 모니터에 식 직접 입력 → [로컬] 결과 출력 (전송 없음)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 속도, 프레임 문자
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin 12                 // D6(GPIO12) ← 상대 TX
#define TxPin 13                 // D7(GPIO13) → 상대 RX
const long LINK_BAUD = 9600;
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
#define LED_PIN LED_BUILTIN      // 온보드 LED (LOW=켜짐)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);
String linkBuf = "";
bool inFrame = false;

// ===== 계산기 공통 함수 (L03_07 과 같은 로직) =====
#define CALC_LIMIT 1e15
String calcError = "";       // "" 정상 / DIV0 / FORMAT / OVF
String calcText  = "";       // 예) "12 + 34 = 46"

// 숫자 또는 소수점 글자인지
bool isDigitOrDot(char c) {
  return (c >= '0' && c <= '9') || c == '.';
}

// 사칙연산 기호인지
bool isOp(char c) {
  return c == '+' || c == '-' || c == '*' || c == '/';
}

// [부호]숫자[.숫자] 형식인지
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

// 숫자 사이 공백("1 2+3") 검사
bool hasSpaceInNumber(String e) {
  int len = e.length();
  for (int i = 0; i < len; i++) {
    if (e.charAt(i) != ' ') continue;
    int p = i - 1; while (p >= 0 && e.charAt(p) == ' ') p--;
    int n = i + 1; while (n < len && e.charAt(n) == ' ') n++;
    if (p >= 0 && n < len && isDigitOrDot(e.charAt(p)) && isDigitOrDot(e.charAt(n))) return true;
  }
  return false;
}

// 둘 다 정수 입력이고 결과도 정수면 "46", 아니면 소수 2자리 "3.50"
String formatNumber(double v, bool asInt) {
  if (v == 0) v = 0;
  if (asInt && v == floor(v)) return String((long long)v);
  return String(v, 2);
}

// 왼쪽 수, 연산자, 오른쪽 수로 계산 (오류면 "" + calcError)
String calcParts(String left, char op, String right) {
  calcError = "";
  calcText = "";
  if (!isNumber(left) || !isNumber(right)) { calcError = "FORMAT"; return ""; }
  double a = left.toDouble();
  double b = right.toDouble();
  double r = 0;
  if (op == '+') r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  else { calcError = "FORMAT"; return ""; }
  if (isnan(r) || fabs(r) >= CALC_LIMIT) { calcError = "OVF"; return ""; }
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  String result = formatNumber(r, asInt);
  calcText = left + " " + String(op) + " " + right + " = " + result;
  return result;
}

// 연산자 위치: 맨 앞 '-'와 연산자 뒤 '-'는 부호로 취급
int findOperator(String e) {
  int len = e.length();
  for (int i = 1; i < len; i++) {
    if (isOp(e.charAt(i)) && isDigitOrDot(e.charAt(i - 1))) return i;
  }
  return -1;
}

// "a 연산자 b" 계산
String calculate(String expr) {
  calcError = "";
  calcText = "";
  expr.trim();
  if (hasSpaceInNumber(expr)) { calcError = "FORMAT"; return ""; }
  expr.replace(" ", "");
  int opPos = findOperator(expr);
  if (opPos < 0) { calcError = "FORMAT"; return ""; }
  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);
  return calcParts(left, op, right);
}
// ===== 계산기 공통 함수 끝 =====

// 프레임 전송
void sendFrame(String cmd, String val) {
  String f = String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
  Serial3.print(f);
  Serial.println("[송신] " + f);
}

// 링크에서 프레임 받기 (완성되면 true, linkBuf = "CMD#VAL")
bool readFrame() {
  while (Serial3.available()) {
    char c = Serial3.read();
    if (c == FRAME_START) { linkBuf = ""; inFrame = true; }
    else if (c == FRAME_END && inFrame) { inFrame = false; return true; }
    else if (inFrame) linkBuf += c;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  Serial3.begin(LINK_BAUD);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  delay(200);
  Serial.println();
  Serial.println("[B] 계산 노드 대기 중");
}

void loop() {
  // 1) A 프레임 처리
  if (readFrame()) processFrame(linkBuf);

  // 2) 로컬 테스트
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      calculate(cmd);
      if (calcError == "") Serial.println("[로컬] " + calcText);
      else Serial.println("[로컬] 오류 " + calcError);
    }
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// "CMD#VAL" 처리 후 회신
void processFrame(String body) {
  Serial.println("[수신] " + String(FRAME_START) + body + String(FRAME_END));
  int sep = body.indexOf(FRAME_SEP);
  if (sep < 0) { sendFrame("ERR", "FRAME"); return; }
  String cmd = body.substring(0, sep);
  String val = body.substring(sep + 1);
  if (cmd == "CALC") {
    String result = calculate(val);
    if (calcError == "") {
      Serial.println("계산: " + calcText);
      sendFrame("RES", result);
      digitalWrite(LED_PIN, LOW);           // 성공 표시
      delay(200);
      digitalWrite(LED_PIN, HIGH);
    } else {
      Serial.println("계산 오류: " + calcError);
      sendFrame("ERR", calcError);
    }
  } else if (cmd == "PING") {
    sendFrame("PONG", val);
  } else {
    sendFrame("ERR", "CMD");
  }
}
// ===== [수정 구간 끝] =====
