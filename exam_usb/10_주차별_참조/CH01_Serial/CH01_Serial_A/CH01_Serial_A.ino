// ============================================================
// CH01 / 패턴 A — 12+34를 입력하면 계산 결과 출력
// [키워드] 사칙연산, 계산식
// [동작] 입력 → calculate → 결과/오류 출력
// [배선] USB만
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / New line
// 조작: 계산식 입력 (예: 12+34, -3*-2, 7/2)
// 결과: 계산 결과 출력 (예: 46), 오류 시 DIV0/FORMAT 출력
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: calcError
// FUNCTION: isOp, findOperator, calculate
// SETUP: Serial.begin(115200)
// LOOP: 입력 → calculate → 결과/오류 출력
// [수정] 연산 종류는 calculate 내부, 출력은 loop 결과 분기. LoRa 계산은 CH14 G 우선.
// [시험 조건 변경 → 수정 위치]
// 출력 메시지 변경   → Serial.println() 부분
// 연산 종류 변경     → calculate 내 switch/if-else
// 입력 형식 변경     → findOperator 로직 (다중 연산자 등)
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
String calcError = "";  // 오류 코드 저장 ("" = 정상, "FORMAT", "DIV0")


// ===== [3. FUNCTION] =====
bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

// [역할] 연산자(+,-,*,/) 위치 탐색
// [입력] e: 연산식 문자열 (예: "12+34", "-3*5")
// [반환] 연산자 위치 인덱스. 없으면 -1
// [주의] 첫 글자가 '-'이면 음수 부호이므로 i=1에서 탐색 시작
int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    // 이전 문자가 숫자/점이고 현재 문자가 연산자면 → 연산자 위치
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

// [역할] 연산식 문자열을 계산하여 결과 문자열 반환
// [예시] "12+34" → "46", "10/0" → "" (calcError="DIV0")
String calculate(String expr) {
  calcError = "";
  expr.trim();
  expr.replace(" ", "");   // 공백 제거

  int opPos = findOperator(expr);
  if (opPos < 0) {
    calcError = "FORMAT";
    return "";
  }

  String left  = expr.substring(0, opPos);
  char   op    = expr.charAt(opPos);
  String right = expr.substring(opPos + 1);

  if (left.length() == 0 || right.length() == 0) {
    calcError = "FORMAT";
    return "";
  }

  double a = left.toDouble();
  double b = right.toDouble();
  double r = 0;

  // ===== [시험 수정 구간: 연산 로직] =====
  if (op == '+')      r = a + b;
  else if (op == '-') r = a - b;
  else if (op == '*') r = a * b;
  else if (op == '/') {
    if (b == 0) { calcError = "DIV0"; return ""; }
    r = a / b;
  }
  // ===== [수정 구간 끝] =====

  // 정수 입력 + 정수 결과 → 정수 출력
  bool asInt = (left.indexOf('.') < 0) && (right.indexOf('.') < 0);
  return (asInt && r == floor(r)) ? String((long)r) : String(r, 2);
}
// ----- 계산기 함수 끝 -----


// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  Serial.println("===========================");
  Serial.println("사칙연산 계산기");
  Serial.println("입력 형식: 12+34, 5*3, 10/2, 7-1");
  Serial.println("소수 지원: 1.5*2, 10/3");
  Serial.println("===========================");
}


// ===== [5. LOOP] =====
void loop() {
  if (Serial.available() > 0) {
    // ===== [시험 수정 구간: 입력 처리] =====
    String input = Serial.readStringUntil('\n');
    input.trim();   // ★ \r 등 제거
    // ===== [수정 구간 끝] =====

    if (input.length() == 0) return;
    Serial.println("입력: " + input);

    String result = calculate(input);

    if (calcError == "") {
      // 연산자 위치 다시 찾아 출력
      int opPos = findOperator(input);
      String left  = input.substring(0, opPos);
      char   op    = input.charAt(opPos);
      String right = input.substring(opPos + 1);
      // [예시] "12+34" → "12 + 34 = 46"
      Serial.println(left + " " + String(op) + " " + right + " = " + result);
    } else if (calcError == "DIV0") {
      Serial.println("오류: 0으로 나눌 수 없습니다.");
    } else {
      Serial.println("오류: 형식이 잘못됨 (예: 12+34)");
    }
    Serial.println("---");
  }
}
