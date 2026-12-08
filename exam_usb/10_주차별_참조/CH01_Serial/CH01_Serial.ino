// ============================================================
// [코드명] CH01_Serial
// [패턴] 통합 참조본 — 사칙연산 계산기 (패턴 A 활성)
// [키워드] 사칙연산, indexOf, substring, toInt, String 함수, char 배열
// [동작] 시리얼 입력 → findOperator → calculate → 결과/오류 출력
// [물리적 배선] USB만
//
// [실기 사용법]
//   분리 패턴 파일을 먼저 열기:
//   A: 사칙연산 → CH01_Serial_A/CH01_Serial_A.ino
//   B: 문자열 함수 → CH01_Serial_B/CH01_Serial_B.ino
//   C: char 배열 변환 → CH01_Serial_C/CH01_Serial_C.ino
//   이 통합본은 원본 대조용. 실제 업로드는 분리 파일 권장.
//
// [검증] 코드 검토 완료 / 하드웨어 미검증
// ============================================================

// ===== [2. GLOBAL] =====
String calcError = "";  // 오류 코드 저장 ("" = 정상, "FORMAT", "DIV0")

// ===== [3. FUNCTION] =====
bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

// 역할: 연산자 위치 탐색 — 첫 숫자/점 뒤에 오는 연산자 인덱스 반환
// 입력: e — 계산식 문자열
// 반환: 연산자 위치. 없으면 -1
int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    // 이전 문자가 숫자/점이고 현재 문자가 연산자면 → 연산자 위치
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

// 역할: 사칙연산 수행 후 결과 문자열 반환
// 입력: expr — 계산식 (예: "12+34", "-3*-2", "10/3")
// 반환: 결과 문자열 (예: "46"). 오류 시 ""이고 calcError에 코드 저장
String calculate(String expr) {
  calcError = "";
  expr.trim();
  expr.replace(" ", "");   // 공백 제거

  int opPos = findOperator(expr);
  if (opPos < 0) {
    calcError = "FORMAT";
    return "";
  }

  String left  = expr.substring(0, opPos);  // [예시] "12+34" → "12"
  char   op    = expr.charAt(opPos);         // [예시] '+'
  String right = expr.substring(opPos + 1); // [예시] "34"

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
      Serial.println(left + " " + String(op) + " " + right + " = " + result);
    } else if (calcError == "DIV0") {
      Serial.println("오류: 0으로 나눌 수 없습니다.");
    } else {
      Serial.println("오류: 형식이 잘못됨 (예: 12+34)");
    }
    Serial.println("---");
  }
}
