// ============================================================
// CH01 / 패턴 B — 문자열을 분리하고 변환한 결과 확인
// [키워드] 문자열, indexOf, substring, trim
// [동작] 문자열 생성 → 위치 찾기 → 추출/변환
// [배선] USB만
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 setup()에서 자동 실행)
// 결과: 문자열 처리 결과 시리얼 모니터 출력 후 종료
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: 추가 없음
// FUNCTION: 추가 없음
// SETUP: String 함수 연습 (trim, indexOf, substring, replace, toInt, toFloat, concat)
// LOOP: 비어있음
// [수정] 시험 입력 문자열로 바꾸고 반복 입력이면 setup 예제를 loop 입력 조건 안으로 이동
// [시험 조건 변경 → 수정 위치]
// 처리할 문자열 변경 → setup 내 String s = "..." 수정
// 구분자 변경        → s.indexOf(',') 의 인자 변경
// 반복 입력 처리     → setup 내용을 loop 의 Serial.available() 블록 안으로 이동
// [조립] 아래 영역별 코드 복사. 이미 선언된 객체/함수 중복 금지.
// setup()/loop()는 각각 하나만 유지. 하드웨어 검증 전.
// ============================================================

// ===== [1. INCLUDE] =====
// 추가 없음

// ===== [2. GLOBAL] =====
// 추가 없음

// ===== [3. FUNCTION] =====
// 추가 없음

// ===== [4. SETUP] =====
void setup() {
  Serial.begin(115200);
  delay(500);

  // ===== [시험 수정 구간: String 함수 연습] =====
  String s = "  Hello, IoT World!  ";

  // length(): 길이 (공백 포함)
  Serial.println("원본: [" + s + "]");
  Serial.println("길이: " + String(s.length()));

  // trim(): 앞뒤 공백 제거
  s.trim();
  Serial.println("trim 후: [" + s + "]"); // "Hello, IoT World!"

  // indexOf(): 위치 찾기
  int commaIdx = s.indexOf(',');
  // [예시] "Hello, IoT World!" 에서 ',' → 위치 5
  Serial.println("',' 위치: " + String(commaIdx));

  // substring(): 부분 문자열
  String word = s.substring(0, commaIdx);
  // [예시] substring(0, 5) → "Hello"
  Serial.println("substring(0, comma): " + word);

  // startsWith(): 접두어 확인
  Serial.println("startsWith Hello: " + String(s.startsWith("Hello"))); // 1(true)
  Serial.println("startsWith IoT  : " + String(s.startsWith("IoT")));   // 0(false)

  // replace(): 치환
  String s2 = s;
  s2.replace("IoT", "Arduino");
  // [예시] "Hello, IoT World!" → "Hello, Arduino World!"
  Serial.println("replace 후: " + s2);

  // toInt() / toFloat()
  String numStr = "42";
  String fltStr = "3.14";
  int    n = numStr.toInt();   // [예시] "42" → 42
  float  f = fltStr.toFloat(); // [예시] "3.14" → 3.14
  Serial.println("toInt: " + String(n));
  Serial.println("toFloat: " + String(f, 2));

  // int/float → String
  Serial.println("String(42): " + String(42));
  Serial.println("String(3.14,2): " + String(3.14, 2));

  // charAt(): i번째 문자
  Serial.println("charAt(0): " + String(s.charAt(0)));  // 'H'

  // concat(): 이어붙이기
  String a = "foo";
  a.concat(" bar");
  Serial.println("concat: " + a);   // "foo bar"
  // ===== [수정 구간 끝] =====
}


// ===== [5. LOOP] =====
void loop() {}
