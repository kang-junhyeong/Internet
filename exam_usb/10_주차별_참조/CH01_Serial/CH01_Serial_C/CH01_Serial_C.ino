// ============================================================
// CH01 / 패턴 C — String과 char 배열을 상호 변환
// [키워드] char 배열, c_str, sprintf
// [동작] 문자열 → 변환 → 출력
// [배선] USB만
// [실행 방법]
// 보드: 1개 (업로드 파일: 이 파일)
// 시리얼: 115200 / No line ending
// 조작: 없음 (업로드 직후 setup()에서 자동 실행)
// 결과: char 배열 ↔ String 변환 결과 시리얼 모니터 출력 후 종료
// [공통] 없음 — 아래 코드만 사용
// [구성] INCLUDE: 추가 없음
// GLOBAL: 추가 없음 (공통 선언만 사용하거나 지역변수 사용)
// FUNCTION: 추가 없음
// SETUP: Serial.begin(115200); msg.toCharArray(buf, msg.length() + 1); msg.c_str(); client.publish(topic, msg.c_str()); client.publish(topic, buf); str1(raw); String(raw); sprintf(tbuf, "%.1f", temp); itoa(count, cbuf, 10)
// LOOP: 문자열 → 변환 → 출력 (해당 조건문과 처리 부분 복사).
// [수정] 버퍼 길이와 널 종료 확인; MQTT 발행 시 c_str() 사용 가능.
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

  // ===== [시험 수정 구간: 변환 연습] =====

  // ---- String → char 배열 (toCharArray) ----
  String msg = "hello world";
  char buf[50];
  msg.toCharArray(buf, msg.length() + 1);  // ★ +1 필수 (null 종단)
  Serial.print("toCharArray: ");
  Serial.println(buf);       // "hello world"

  // ---- String → const char* (c_str) ----
  // ★ c_str()은 String 객체가 살아있는 동안만 유효
  const char* cptr = msg.c_str();
  Serial.print("c_str: ");
  Serial.println(cptr);      // "hello world"

  // MQTT publish 사용 예:
  // client.publish(topic, msg.c_str());          // 간편 방법
  // client.publish(topic, buf);                  // toCharArray 방법

  // ---- char 배열 → String ----
  char raw[] = "sensor data";
  String str1(raw);                              // 생성자 방법
  String str2 = String(raw);                     // 명시적 방법
  Serial.println("char→String: " + str1);
  Serial.println("char→String: " + str2);

  // ---- 숫자 → char 배열 (sprintf 사용) ----
  float temp = 25.6;
  char tbuf[20];
  sprintf(tbuf, "%.1f", temp);  // "25.6"
  Serial.print("sprintf float: ");
  Serial.println(tbuf);

  // int → char[]
  int count = 42;
  char cbuf[10];
  itoa(count, cbuf, 10);     // 10진수
  Serial.print("itoa: ");
  Serial.println(cbuf);      // "42"

  // ===== [수정 구간 끝] =====
}


// ===== [5. LOOP] =====
void loop() {}
