// ================================================================
// 코드명   : CH01_Serial_A
// 용도     : 시리얼 사칙연산 계산기 (12+34, 5*3, 10/2, 7-1)
// 원본     : CH01_Serial.ino 패턴 A
// 수정할곳 : 없음 (그대로 사용 가능) / LoRa B보드에서 calculate() 복사 활용
// 검증상태 : 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ============================================================
// [5존 조립 가이드: 사칙연산 계산기]
// 시험 키워드: "계산기", "사칙연산", "String 파싱", "연산자 위치"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   String calcError = "";
//               bool isOp(char c), int findOperator(String), String calculate(String)
// [3. FUNCTION] findOperator() — 연산자 위치 / calculate() — 연산 결과 반환
//               [결합] CH14 LoRa 계산기 B보드에서 그대로 복사 사용
// [4. SETUP]    Serial.begin(115200);
// [5. LOOP]     input = readStringUntil('\n'); input.trim();
//               result = calculate(input);
//               if (calcError == "") → 결과 출력 / else → 오류 출력
//
// [수정 예시] LoRa 수신 식 계산 → 회신:
//   String result = calculate(loraExpr);
//   String reply = (calcError=="") ? "RES="+result : "ERR="+calcError;
//   loraSend(PEER_ADDR, reply);
// [수정 예시] 프레임 "@CMD#VAL!" 파싱:
//   int at=rx.indexOf('@'); int hash=rx.indexOf('#'); int ex=rx.indexOf('!');
//   String cmd=rx.substring(at+1,hash); String val=rx.substring(hash+1,ex);
// ============================================================

// ----- 계산기 함수 (여기부터 복사) -----
String calcError = "";  // 오류 코드 저장 ("" = 정상, "FORMAT", "DIV0")

bool isOp(char c) { return c=='+' || c=='-' || c=='*' || c=='/'; }

// 연산자 위치 탐색: 첫 번째 숫자/소수점 다음에 오는 연산자
int findOperator(String e) {
  for (int i = 1; i < (int)e.length(); i++) {
    char c = e.charAt(i);
    char p = e.charAt(i - 1);
    // 이전 문자가 숫자/점이고 현재 문자가 연산자면 → 연산자 위치
    if (isOp(c) && (p >= '0' && p <= '9' || p == '.')) return i;
  }
  return -1;
}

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

void setup() {
  Serial.begin(115200);
  Serial.println("===========================");
  Serial.println("사칙연산 계산기");
  Serial.println("입력 형식: 12+34, 5*3, 10/2, 7-1");
  Serial.println("소수 지원: 1.5*2, 10/3");
  Serial.println("===========================");
}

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
