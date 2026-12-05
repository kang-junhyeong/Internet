/*
 * ==================================================================
 * 코드명   : C4_02_UARTCalc_B
 * 분류     : [자체] 12장 UART 보드↔보드 계산기 — B 보드(계산 담당)
 * 구현 기능: A 가 보낸 식 한 줄(예 "12+34")을 받아 계산 → 결과를 A 로 회신
 *              성공 "RES=46"  /  0으로 나누기 "ERR=DIV0"  /  연산자 없음 "ERR=NOOP"
 *              숫자 형식 오류 "ERR=SYNTAX"  /  % 에 소수 "ERR=MOD"
 *            B 시리얼 모니터에도 "[A->B] 12+34  →  RES=46" 출력.
 *            B 시리얼 모니터에 직접 식을 쳐도 계산 결과를 출력(A 없이 혼자 시험용, 회신 안 함).
 *            파싱 규칙(CH01_X06_Calculator 와 동일): 공백 무시("12 + 34"), 끝의 '=' 허용, 음수("-5*-2"),
 *            실수("1.5+2.25"), 연산자 + - * / %, 연산자는 1번째 글자 이후 "숫자/소수점 바로 뒤"의 것.
 * 장/주차  : 12장 시리얼 통신 + 1장 String 파싱 / 12주
 * 출처     : 자체 제작 (계산 함수: 02_교재_강의_기본실습/CH01_Serial_String/_EXTRA_자체제작/CH01_X06_Calculator,
 *            SoftwareSerial Serial3(12,13): original_code/CH13/CH13-01_SoftwareSerial_snippet_lec.txt)
 * 준비 부품: NodeMCU 2 (A, B), 점퍼선 3
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : A D7(TX) → B D6(GPIO12, RX) / A D6(RX) ← B D7(GPIO13, TX) / A GND ─ B GND (공통 GND 필수)
 *            상대 스케치: C4_02_UARTCalc_A
 * 시리얼   : 시리얼 모니터 115200 bps, 줄 끝 "새 줄" / 링크 9600 bps
 * 입력 예시: (A 에서 수신) 12+34   7/0   -5*-2   1.5 + 2.25   10%3   abc   7/2
 * 예상 출력: B 창 "[A->B] 12+34  →  RES=46"   A 로 "RES=46\n" 회신
 *            7/0 → ERR=DIV0 / -5*-2 → RES=10 / 1.5 + 2.25 → RES=3.75 / 10%3 → RES=1 / abc → ERR=NOOP / 7/2 → RES=3.50
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 링크 속도, 소수 자릿수, 응답 접두어
 *            [시험 수정 구간: 연산 처리] → 연산자 추가(예 '^')
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#define RxPin 12                     // D6 수신 ← A 의 D7
#define TxPin 13                     // D7 송신 → A 의 D6
const long LINK_BAUD = 9600;         // 링크 속도 (A 와 같게)
const int DECIMALS = 2;              // 정수가 아닌 결과의 소수 자릿수
const String OPERATORS = "+-*/%";    // 인식할 연산자
const String RES_PREFIX = "RES=";    // 성공 응답 접두어
const String ERR_PREFIX = "ERR=";    // 실패 응답 접두어
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin);

String linkBuf = "";   // 링크 수신 버퍼
String resultMsg = ""; // calculate() 결과 ("RES=46" 또는 "ERR=DIV0")

// 숫자 형식(부호 1개, 소수점 최대 1개, 숫자 1개 이상) 검사
bool isNumber(String s) {
  if (s.length() == 0) return false;
  int start = 0, dots = 0, digits = 0;
  if (s.charAt(0) == '-' || s.charAt(0) == '+') start = 1;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c == '.') { if (++dots > 1) return false; }
    else if (isDigit(c)) digits++;
    else return false;
  }
  return digits > 0;
}

// 정수면 정수로, 아니면 소수 DECIMALS 자리
String formatNumber(double v) {
  if (v < 2000000000.0 && v > -2000000000.0 && v == (double)(long)v) return String((long)v);
  return String(v, DECIMALS);
}

// 식 계산 → resultMsg 에 "RES=값" 또는 "ERR=코드". 성공 true
bool calculate(String expr) {
  expr.replace(" ", "");                                   // 공백 제거
  if (expr.endsWith("=")) expr.remove(expr.length() - 1);  // "12+34=" 허용
  if (expr.length() == 0) { resultMsg = ERR_PREFIX + "EMPTY"; return false; }

  // 연산자 찾기: 1번 인덱스부터, 바로 앞이 숫자/소수점인 연산자 (맨 앞 '-' 는 부호)
  int opPos = -1;
  for (int i = 1; i < (int)expr.length(); i++) {
    char c = expr.charAt(i);
    char prev = expr.charAt(i - 1);
    if (OPERATORS.indexOf(c) >= 0 && (isDigit(prev) || prev == '.')) { opPos = i; break; }
  }
  if (opPos == -1) { resultMsg = ERR_PREFIX + "NOOP"; return false; }

  String leftStr  = expr.substring(0, opPos);
  char op         = expr.charAt(opPos);
  String rightStr = expr.substring(opPos + 1);
  if (!isNumber(leftStr) || !isNumber(rightStr)) { resultMsg = ERR_PREFIX + "SYNTAX"; return false; }

  double a = leftStr.toDouble();
  double b = rightStr.toDouble();
  bool bothInt = (leftStr.indexOf('.') < 0 && rightStr.indexOf('.') < 0);
  double r = 0;

  // ===== [시험 수정 구간: 연산 처리] =====
  switch (op) {
    case '+': r = a + b; break;
    case '-': r = a - b; break;
    case '*': r = a * b; break;
    case '/':
      if (b == 0) { resultMsg = ERR_PREFIX + "DIV0"; return false; }
      r = a / b; break;
    case '%':
      if (!bothInt) { resultMsg = ERR_PREFIX + "MOD"; return false; }
      if ((long)b == 0) { resultMsg = ERR_PREFIX + "DIV0"; return false; }
      r = (long)a % (long)b; break;
    default:
      resultMsg = ERR_PREFIX + "NOOP"; return false;
  }
  // ===== [연산 처리 끝] =====

  resultMsg = RES_PREFIX + formatNumber(r);
  return true;
}

// 1회 실행
void setup() {
  Serial.begin(115200);
  Serial3.begin(LINK_BAUD);
  Serial.println();
  Serial.println("UART 계산기 B (계산 담당) 준비 — A 의 식을 기다립니다");
  Serial.println("(이 창에 직접 식을 쳐도 계산 결과만 출력)");
}

// 반복: A 로부터 식 수신 → 계산 → 회신 / 로컬 입력 계산
void loop() {
  // A 에서 온 식
  while (Serial3.available()) {
    char ch = Serial3.read();
    if (ch == '\n') {
      linkBuf.trim();
      if (linkBuf.length() > 0) {
        calculate(linkBuf);
        Serial3.print(resultMsg + "\n");                      // A 로 회신
        Serial.println("[A->B] " + linkBuf + "  →  " + resultMsg);
      }
      linkBuf = "";
    }
    else if (linkBuf.length() < 100) linkBuf += ch;
  }

  // 로컬 시험용 입력
  if (Serial.available()) {
    String expr = Serial.readStringUntil('\n');
    expr.trim();
    if (expr.length() > 0) {
      calculate(expr);
      Serial.println("[local] " + expr + "  →  " + resultMsg);
    }
  }
}
