/*
 * ==================================================================
 * 코드명   : CH01_X02_IntInput_Validate
 * 분류     : [자체] 보충 — 정수 입력(toInt) + 입력 검증
 * 구현 기능: 시리얼로 정수 입력 → 숫자 형식 검사(부호 허용) → toInt() 변환 → 범위 검사
 *            → 결과(값, 2배, 진법) 출력. "abc", "12a", "" 등은 오류 메시지
 *            (toInt()는 숫자가 아니면 0을 돌려주므로 "0" 입력과 구별하려면 검사가 꼭 필요)
 * 장/주차  : 1장 시리얼·String 응용 / 1주
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 512   /  -7   /  abc   /  2000
 * 예상 출력: 입력값: 512, 2배: 1024, HEX: 200  /  오류: 정수가 아닙니다 → abc  /  오류: 범위(0~1023) 밖
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 최소/최대값
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const long MIN_VAL = -1023;   // 허용 최소값
const long MAX_VAL = 1023;    // 허용 최대값 (예: PWM 0~1023 이면 MIN_VAL=0)
// ===== [수정 구간 끝] =====

String rcvString = "";

// 문자열이 정수 형식(부호 1개 + 숫자 1개 이상)인지 검사
bool isInteger(String s) {
  if (s.length() == 0) return false;
  int start = 0;
  if (s.charAt(0) == '-' || s.charAt(0) == '+') start = 1;   // 앞 부호 허용
  if (start == (int)s.length()) return false;                 // 부호만 있음
  for (int i = start; i < (int)s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;                  // 숫자 아닌 문자
  }
  return true;
}

// 1회 실행: 안내 출력
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("정수를 입력하세요 (" + String(MIN_VAL) + " ~ " + String(MAX_VAL) + ")");
}

// 무한 반복: 한 줄 받아 검사 후 결과 출력
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();   // '\r', 공백 제거

    if (!isInteger(rcvString)) {
      Serial.println("오류: 정수가 아닙니다 → " + rcvString);
      return;
    }
    long val = rcvString.toInt();   // 문자열 → 정수
    if (val < MIN_VAL || val > MAX_VAL) {
      Serial.println("오류: 범위(" + String(MIN_VAL) + "~" + String(MAX_VAL) + ") 밖 → " + String(val));
      return;
    }
    Serial.print("입력값: " + String(val));
    Serial.print(", 2배: " + String(val * 2));
    Serial.print(", HEX: ");
    Serial.println(val, HEX);
  }
}
