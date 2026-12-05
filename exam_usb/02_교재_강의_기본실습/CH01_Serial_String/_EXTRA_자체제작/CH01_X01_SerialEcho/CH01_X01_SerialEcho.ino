/*
 * ==================================================================
 * 코드명   : CH01_X01_SerialEcho
 * 분류     : [자체] 보충 — 시리얼 문자열 입력 에코 (교재 실험 1-9 구조 + trim)
 * 구현 기능: 시리얼 모니터에서 한 줄 입력 → trim()으로 공백/'\r' 제거 → 그대로 되돌려 출력(에코),
 *            길이·대문자 변환·빈 줄 여부도 함께 출력
 * 장/주차  : 1장 시리얼 응용 / 1주
 * 출처     : 자체 제작 (기반: 교재 실험 1-9 CH01_16_SerialReadStringUntil)
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" 권장 (Both NL & CR 도 trim으로 처리됨)
 * 입력 예시: hello koreatech
 * 예상 출력: [ECHO] hello koreatech / 길이: 15 / 대문자: HELLO KOREATECH
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 에코 앞 문구
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const String ECHO_PREFIX = "[ECHO] ";   // 에코 앞에 붙일 문구
// ===== [수정 구간 끝] =====

String rcvString = "";   // 수신 문자열

// 1회 실행: 시리얼 시작, 안내 출력
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("문자열을 입력하세요 (줄 끝: 새 줄)");
}

// 무한 반복: 한 줄 받으면 에코
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n'); // '\n' 앞까지 읽음
    rcvString.trim();                          // 앞뒤 공백, '\r' 제거

    if (rcvString.length() == 0) {            // 빈 줄 처리
      Serial.println("(빈 입력)");
      return;
    }

    Serial.println(ECHO_PREFIX + rcvString);
    Serial.println("길이: " + String(rcvString.length()));

    String upper = rcvString;   // 원본 보존을 위해 복사
    upper.toUpperCase();        // toUpperCase()는 자기 자신을 바꿈(반환값 없음)
    Serial.println("대문자: " + upper);
  }
}
