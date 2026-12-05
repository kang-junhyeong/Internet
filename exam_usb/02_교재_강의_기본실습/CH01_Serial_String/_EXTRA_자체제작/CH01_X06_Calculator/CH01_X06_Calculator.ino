/*
 * ==================================================================
 * 코드명   : CH01_X06_Calculator
 * 분류     : [자체] 보충 — 시리얼 사칙연산 계산기 (작년 기출 MQTT 계산기의 계산 부분)
 * 구현 기능: 시리얼로 "12+34", "7/2", "-5*3", "10--3", "1.5 + 2.25" 같은 식 입력
 *            → 연산자 위치 찾기 → 좌/우 피연산자 검사 → + - * / % 계산 → "12+34=46" 출력
 *            0으로 나누기, 연산자 없음, 숫자 형식 오류는 ERROR 메시지
 * 장/주차  : 1장 시리얼·String 응용 (3장 MQTT 계산기 CH03_X03 에서 같은 함수 사용)
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 12+34  /  7/0  /  7/2  /  -5*-2  /  1.5+2.25  /  10%3  /  abc
 * 예상 출력: 12+34=46 / ERROR: divide by zero / 7/2=3.50 / -5*-2=10 / 1.5+2.25=3.75 / 10%3=1 / ERROR: no operator
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 소수 자릿수
 *            [시험 수정 구간: 연산 처리] 검색 → 연산자 추가(예: '^' 거듭제곱)
 * 원본 대비: 해당 없음(자체 제작). 식은 연산자 1개만 지원 ("1+2+3" → ERROR: bad number).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int DECIMALS = 2;              // 정수가 아닌 결과의 소수 자릿수
const String OPERATORS = "+-*/%";    // 인식할 연산자 목록
// ===== [수정 구간 끝] =====

String rcvString = "";
String resultMsg = "";   // calculate() 결과 문자열 ("12+34=46" 또는 "ERROR: ...")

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

// 결과가 정수면 정수로, 아니면 소수 DECIMALS 자리로 문자열 변환
String formatNumber(double v) {
  if (v < 2000000000.0 && v > -2000000000.0 && v == (double)(long)v) return String((long)v);
  return String(v, DECIMALS);
}

// 식 expr 을 계산해 resultMsg 에 저장. 성공 true / 실패 false
bool calculate(String expr) {
  expr.replace(" ", "");                       // 공백 제거 "12 + 34" → "12+34"
  if (expr.endsWith("=")) expr.remove(expr.length() - 1);   // "12+34=" 허용

  // 연산자 찾기: 1번 인덱스부터, 바로 앞 글자가 숫자/소수점인 연산자 (앞의 '-'는 부호로 취급)
  int opPos = -1;
  for (int i = 1; i < (int)expr.length(); i++) {
    char c = expr.charAt(i);
    char prev = expr.charAt(i - 1);
    if (OPERATORS.indexOf(c) >= 0 && (isDigit(prev) || prev == '.')) { opPos = i; break; }
  }
  if (opPos == -1) { resultMsg = "ERROR: no operator"; return false; }

  String leftStr  = expr.substring(0, opPos);   // 연산자 앞
  char op         = expr.charAt(opPos);         // 연산자
  String rightStr = expr.substring(opPos + 1);  // 연산자 뒤
  if (!isNumber(leftStr) || !isNumber(rightStr)) { resultMsg = "ERROR: bad number"; return false; }

  double a = leftStr.toDouble();    // toDouble: 64비트 실수 (toFloat 은 32비트라 큰 수 오차)
  double b = rightStr.toDouble();
  bool bothInt = (leftStr.indexOf('.') < 0 && rightStr.indexOf('.') < 0);
  double r = 0;

  // ===== [시험 수정 구간: 연산 처리] =====
  switch (op) {
    case '+': r = a + b; break;
    case '-': r = a - b; break;
    case '*': r = a * b; break;
    case '/':
      if (b == 0) { resultMsg = "ERROR: divide by zero"; return false; }
      r = a / b; break;
    case '%':
      if (!bothInt) { resultMsg = "ERROR: % needs integers"; return false; }
      if ((long)b == 0) { resultMsg = "ERROR: divide by zero"; return false; }
      r = (long)a % (long)b; break;
    default:
      resultMsg = "ERROR: unknown operator"; return false;
  }
  // ===== [연산 처리 끝] =====

  resultMsg = leftStr + op + rightStr + "=" + formatNumber(r);
  return true;
}

// 1회 실행: 안내 출력
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("계산식을 입력하세요 (예: 12+34, 7/2, -5*3)");
}

// 무한 반복: 식 한 줄 받아 계산 결과 출력
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    if (rcvString.length() == 0) return;

    calculate(rcvString);          // 성공/실패 모두 resultMsg 에 결과
    Serial.println(resultMsg);
  }
}
