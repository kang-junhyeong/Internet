/*
 * ==================================================================
 * 코드명   : CH01_X11_CRLF_Trim
 * 분류     : [자체] 보충 — 줄 끝 문자(CR '\r' / LF '\n') 확인과 trim() 효과
 * 구현 기능: 받은 한 줄의 각 바이트를 10진/16진 코드로 보여 주고,
 *            trim() 전·후 길이와 "LED ON" 비교 결과(==)를 출력.
 *            시리얼 모니터 줄바꿈 옵션별 차이를 눈으로 확인하는 용도.
 *              새 줄(NL)        → 끝에 0x0A 만  → readStringUntil('\n') 결과에 남는 것 없음
 *              Both NL & CR     → 0x0D 0x0A     → '\r'(0x0D)이 남아 길이 +1, == 비교 실패 → trim() 필요
 *              캐리지 리턴(CR)  → 0x0D 만       → '\n'이 안 와서 1초 타임아웃 후 반환
 * 장/주차  : 1장 시리얼 / 1주 (교재 실험 1-8 의 "새 줄" 조건 설명용)
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄바꿈 옵션을 바꿔 가며 시험
 * 입력 예시: LED ON   (옵션: Both NL & CR)
 * 예상 출력: 바이트: 76(0x4C) 69(0x45) 68(0x44) 32(0x20) 79(0x4F) 78(0x4E) 13(0x0D)
 *            trim 전 길이: 7, == "LED ON" ? false / trim 후 길이: 6, == "LED ON" ? true
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 비교 문자열
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const String COMPARE_STR = "LED ON";   // 비교할 명령
// ===== [수정 구간 끝] =====

// 문자열의 각 바이트 코드를 출력
void printBytes(String s) {
  Serial.print("바이트: ");
  for (int i = 0; i < (int)s.length(); i++) {
    byte b = s.charAt(i);
    Serial.print(b);              // 10진 코드
    Serial.print("(0x");
    if (b < 0x10) Serial.print("0");
    Serial.print(b, HEX);         // 16진 코드
    Serial.print(") ");
  }
  Serial.println();
}

// 1회 실행: 안내
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("'" + COMPARE_STR + "' 을 입력해 보세요. 줄바꿈 옵션을 바꿔 가며 비교");
}

// 무한 반복: 한 줄 받아 trim 전후 비교
void loop() {
  if (Serial.available()) {
    String raw = Serial.readStringUntil('\n');   // '\n' 은 빠지고 '\r' 은 남을 수 있음
    printBytes(raw);
    Serial.println("trim 전 길이: " + String(raw.length()) + ", == \"" + COMPARE_STR + "\" ? " + String(raw == COMPARE_STR ? "true" : "false"));

    String trimmed = raw;
    trimmed.trim();                               // 앞뒤 공백, '\r', '\n', 탭 제거 (자기 자신을 바꿈)
    Serial.println("trim 후 길이: " + String(trimmed.length()) + ", == \"" + COMPARE_STR + "\" ? " + String(trimmed == COMPARE_STR ? "true" : "false"));
    Serial.println("----");
  }
}
