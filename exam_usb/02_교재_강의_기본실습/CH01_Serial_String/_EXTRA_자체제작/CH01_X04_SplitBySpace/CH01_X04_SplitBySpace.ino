/*
 * ==================================================================
 * 코드명   : CH01_X04_SplitBySpace
 * 분류     : [자체] 보충 — 공백으로 단어 나누기 (indexOf + substring)
 * 구현 기능: "LED 1 ON" 같은 한 줄을 공백 기준으로 나눠 String 배열에 저장, 개수와 각 단어 출력
 *            (공백이 여러 개 연속이어도 빈 단어는 건너뜀). 첫 단어 = 명령, 나머지 = 인자 예시
 * 장/주차  : 1장 String 응용 / 1주
 * 출처     : 자체 제작 (교재 실험 1-4 indexOf/substring 응용)
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: LED 1 ON    /   SET   TEMP  25
 * 예상 출력: 단어 수: 3 / [0] LED / [1] 1 / [2] ON / 명령=LED, 인자1=1, 인자2=ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 구분 문자, 최대 단어 수
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char SEP = ' ';        // 구분 문자 (공백). ',' 로 바꾸면 쉼표 분리
const int MAX_TOKENS = 10;   // 최대 단어 수
// ===== [수정 구간 끝] =====

String tokens[MAX_TOKENS];   // 나눈 단어 저장
String rcvString = "";

// str 을 SEP 기준으로 나눠 tokens[]에 넣고 개수 반환
int splitString(String str) {
  int count = 0;
  int from = 0;
  while (from <= (int)str.length() && count < MAX_TOKENS) {
    int pos = str.indexOf(SEP, from);          // 다음 구분 문자 위치
    if (pos == -1) pos = str.length();         // 없으면 끝까지
    String word = str.substring(from, pos);    // from 포함, pos 미포함
    if (word.length() > 0) {                   // 연속 공백 → 빈 단어 무시
      tokens[count++] = word;
    }
    from = pos + 1;
  }
  return count;
}

// 1회 실행: 안내 출력
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("공백으로 구분된 문장을 입력하세요 (예: LED 1 ON)");
}

// 무한 반복: 한 줄 받아 분리 결과 출력
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();

    int n = splitString(rcvString);
    Serial.println("단어 수: " + String(n));
    for (int i = 0; i < n; i++) {
      Serial.println("[" + String(i) + "] " + tokens[i]);
    }
    if (n >= 1) {   // 첫 단어 = 명령, 나머지 = 인자
      String line = "명령=" + tokens[0];
      for (int i = 1; i < n; i++) line += ", 인자" + String(i) + "=" + tokens[i];
      Serial.println(line);
    }
  }
}
