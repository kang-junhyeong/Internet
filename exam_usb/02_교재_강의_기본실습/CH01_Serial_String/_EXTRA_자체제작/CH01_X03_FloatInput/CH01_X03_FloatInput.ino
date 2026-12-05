/*
 * ==================================================================
 * 코드명   : CH01_X03_FloatInput
 * 분류     : [자체] 보충 — 실수 입력(toFloat) + 입력 검증
 * 구현 기능: 시리얼로 실수 입력(예: 23.5, -0.75, 10) → 형식 검사(부호, 소수점 1개) → toFloat()
 *            → 소수 자릿수 지정 출력, 섭씨→화씨 변환 예시 출력
 * 장/주차  : 1장 시리얼·String 응용 / 1주
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 23.5   /  -0.75   /  1.2.3
 * 예상 출력: 입력값: 23.50 / x2 = 47.00 / 섭씨 23.50 → 화씨 74.30   /  오류: 실수가 아닙니다 → 1.2.3
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 소수 자릿수
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int DECIMALS = 2;   // 출력 소수 자릿수
// ===== [수정 구간 끝] =====

String rcvString = "";

// 문자열이 실수 형식(부호 1개, 소수점 최대 1개, 숫자 1개 이상)인지 검사
bool isNumber(String s) {
  if (s.length() == 0) return false;
  int start = 0, dots = 0, digits = 0;
  if (s.charAt(0) == '-' || s.charAt(0) == '+') start = 1;
  for (int i = start; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c == '.') { dots++; if (dots > 1) return false; }
    else if (isDigit(c)) digits++;
    else return false;
  }
  return digits > 0;
}

// 1회 실행: 안내 출력
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("실수를 입력하세요 (예: 23.5)");
}

// 무한 반복: 한 줄 받아 실수로 변환 후 출력
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();

    if (!isNumber(rcvString)) {
      Serial.println("오류: 실수가 아닙니다 → " + rcvString);
      return;
    }
    float val = rcvString.toFloat();   // 문자열 → 실수
    Serial.println("입력값: " + String(val, DECIMALS));       // String(실수, 자릿수)
    Serial.println("x2 = " + String(val * 2, DECIMALS));
    float f = val * 9.0 / 5.0 + 32.0;                          // 섭씨 → 화씨 예시
    Serial.println("섭씨 " + String(val, DECIMALS) + " → 화씨 " + String(f, DECIMALS));
  }
}
