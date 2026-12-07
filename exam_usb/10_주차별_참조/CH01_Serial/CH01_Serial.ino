// ==============================================================
// [CH01 기능 구성표]
// ┌──────────┬────────────────────────────────────────────┬──────────────┐
// │ 패턴     │ 용도                                       │ 분리파일     │
// ├──────────┼────────────────────────────────────────────┼──────────────┤
// │ 패턴 A   │ 시리얼 사칙연산 계산기 (12+34 → 46)        │ _A/          │
// │ 패턴 B   │ String 함수 종합 예제 (참조용)              │ _B/          │
// │ 패턴 C   │ String ↔ char 배열 변환 (MQTT publish)     │ _C/          │
// └──────────┴────────────────────────────────────────────┴──────────────┘
// 시험 전략: 계산기 → 패턴 A (LoRa 계산기 B보드에서 calculate() 복사)
//            String 함수 복습 → 패턴 B  / MQTT publish 변환 → 패턴 C
// ==============================================================

// ================================================================
// CH01 Serial — 시리얼 통신 & String 처리 패턴 참조
// 코드명   : CH01_Serial
// 기능     : 시리얼 입출력, String 함수, 사칙연산, char 배열 변환
// 장·주차  : 1장 (Arduino 기초 / 시리얼 통신)
// 출처     : 교재 1장 / 기초 실습
// 부품     : ESP8266 NodeMCU (추가 부품 없음)
// 라이브러리: 없음 (내장 String)
// 핀       : 없음
// 시리얼   : 115200 bps
// 인터넷   : 불필요
// 입력 예시: "12+34", "5.5*2", "10/0"
// 예상 출력: "12 + 34 = 46"
// 수정할 부분: 없음 (그대로 사용 가능)
// 검증 상태: 코드 검토 완료 / 실제 하드웨어 검증 필요
// ================================================================

// ----------------------------------------------------------------
// [필기] 시리얼 통신 & String 함수
// ----------------------------------------------------------------
// Serial.begin(115200)       : 시리얼 초기화 (보레이트)
// Serial.print(val)          : 출력 (줄바꿈 없음)
// Serial.println(val)        : 출력 + \r\n (줄바꿈)
// Serial.available()         : 수신 버퍼 바이트 수 반환 (>0 이면 데이터 있음)
// Serial.read()              : 1바이트 읽기 (없으면 -1)
// Serial.readStringUntil(c)  : c 문자 직전까지 읽기 (c는 버려짐, 타임아웃 1초)
//                              '\n'까지 읽으면 '\r'이 남을 수 있음 → trim() 필요
// Serial.readString()        : 타임아웃까지 전부 읽기 (사용 주의)
//
// String 주요 함수:
//   str.length()             : 문자열 길이
//   str.toInt()              : 정수 변환. 비숫자 → 0
//   str.toFloat()            : 부동소수 변환
//   str.toDouble()           : double 변환 (정밀도 더 높음)
//   str.substring(from)      : from 위치부터 끝
//   str.substring(from, to)  : from~to-1 (to 미포함)
//   str.indexOf(char)        : 첫 번째 위치 (없으면 -1)
//   str.indexOf(char, from)  : from 이후 첫 번째 위치
//   str.trim()               : 앞뒤 공백·\r·\n 제거 (★readStringUntil 후 필수)
//   str.startsWith(prefix)   : 접두어 일치 여부 (bool)
//   str.endsWith(suffix)     : 접미어 일치 여부 (bool)
//   str.replace(old, new)    : old 전부 new로 치환
//   str.charAt(i)            : i번째 문자 (char)
//   str.concat(s)            : 이어붙이기 (+=와 동일)
//   str.toUpperCase()        : 대문자 변환 (in-place)
//   str.toLowerCase()        : 소문자 변환 (in-place)
//
// 타입 변환:
//   int    → String: String(value)
//   float  → String: String(value, 소수자리수)  예: String(3.14, 2) → "3.14"
//   double → String: String(value, 소수자리수)
//   String → int   : str.toInt()
//   String → float : str.toFloat()
//   String → double: str.toDouble()
//
// char 배열 ↔ String:
//   String → char[]: str.toCharArray(buf, str.length()+1)
//                    또는 str.c_str() (const char*, 임시)
//   char[] → String: String str(buf);  또는  String str = String(buf);
//   MQTT publish: client.publish(topic, str.c_str())  ← c_str() 간편
//
// 주의: String 동적 할당 → 메모리 단편화 가능. 짧은 문자열에 사용.
//       ESP8266 힙 작음 → 긴 String 반복 생성 주의.
// ----------------------------------------------------------------


// ============================================================
// [기능 조립 가이드: 시리얼 사칙연산 계산기]
// 시험 키워드: "계산기", "사칙연산", "readStringUntil", "indexOf"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   String calcError = "";
//               bool isOp(char c) / int findOperator(String e) / String calculate(String e)
// [3. FUNCTION] findOperator(): 연산자 위치 탐색
//               calculate(): 파싱 → 연산 → 결과 반환
// [4. SETUP]    Serial.begin(115200);
// [5. LOOP]     input = Serial.readStringUntil('\n'); input.trim();
//               String result = calculate(input);
//               if (calcError == "") → 출력 / else → 오류 출력
//
// [수정 조건] LoRa 계산기로 활용:
//   CH14 B보드에서 calculate() 함수 그대로 복사 사용 가능
// [수정 예시] 구분자 ' ' → ',': indexOf(','), substring(0,c), substring(c+1)
// [수정 예시] 프레임 "@CMD#VAL!":
//   int at=rx.indexOf('@'); int hash=rx.indexOf('#'); int ex=rx.indexOf('!');
//   String cmd=rx.substring(at+1,hash); String val=rx.substring(hash+1,ex);
// [수정 예시] 프레임 "!CMD@VAL#":
//   int ex=rx.indexOf('!'); int at=rx.indexOf('@'); int hash=rx.indexOf('#');
//   String cmd=rx.substring(ex+1,at); String val=rx.substring(at+1,hash);
// ============================================================

// ================================================================
//  패턴 A (메인, compilable) — 시리얼 사칙연산 계산기
//  용도: 모니터에 "12+34" 형식 입력 → 계산 결과 출력
//        지원 연산자: + - * /
//        정수 입력이면 정수 결과, 소수점 포함이면 소수 2자리 결과
//  시리얼 모니터: 115200 / 줄끝: Newline (또는 Both NL&CR)
// ================================================================
// ================================================================
// [패턴 A 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "시리얼 모니터에서 계산식을 입력받아 결과를 출력하라"
//   2. LoRa/MQTT 계산기 B 보드의 계산 엔진으로 사용 (CH14 패턴 G 에 복사)
//   3. 기초 String 파싱 연습 (findOperator, calculate 함수)
// 활성화 방법: 현재 활성 상태. 다른 패턴 사용 시 이 setup/loop를 /* */ 로 감싸기
// 주의: setup() 과 loop() 는 하나만 활성화해야 함
// [수정 예시] 소수점 자릿수 변경: String(r, 4) 로 변경 (기본 2자리)
// [수정 예시] "DIV0" 오류 메시지 변경: calcError="DIV0" → ERR="0으로 나누기 불가" 로 출력 변경
// [추가 예시] LoRa 계산기로 활용: CH14 패턴 G 의 calculate() 함수는 이 패턴과 동일 구조
// ================================================================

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


// ============================================================
// [기능 조립 가이드: String 함수 참조]
// 시험 키워드: "String 함수", "trim", "indexOf", "substring", "toInt"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   없음
// [3. FUNCTION] 없음
// [4. SETUP]    Serial.begin(115200); → 함수 호출 → println 출력
// [5. LOOP]     비워둠 (한 번만 실행)
//
// [수정 조건] 특정 함수만 테스트:
//   trim()     : 앞뒤 공백·\r·\n 제거 (readStringUntil 후 필수)
//   indexOf()  : 문자 위치 반환 (없으면 -1)
//   substring(): substring(from, to) — to 미포함
//   startsWith/endsWith: 접두어·접미어 확인
// ============================================================

// ================================================================
//  패턴 B — String 함수 활용 종합 예제
//  용도: 다양한 String 함수를 한 곳에서 확인 (필기 대조용)
//  시리얼: 115200 / 줄끝: Newline
// ================================================================
// ================================================================
// [패턴 B 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. String 함수 동작을 직접 확인하고 싶을 때 (디버깅 참조용)
//   2. 필기 개념에서 String 함수 사용 예제가 필요할 때
// 활성화 방법:
//   1. 위 패턴 A setup()/loop() 를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// 주의: setup() 과 loop() 는 하나만 활성화해야 함 (이 패턴은 loop가 비어있음)
// ================================================================
/*
void setup() {
  Serial.begin(115200);
  delay(500);

  // ===== [시험 수정 구간: String 함수 연습] =====
  String s = "  Hello, IoT World!  ";

  // length(): 길이
  Serial.println("원본: [" + s + "]");
  Serial.println("길이: " + String(s.length()));  // 공백 포함 길이

  // trim(): 앞뒤 공백 제거
  s.trim();
  Serial.println("trim 후: [" + s + "]");         // "Hello, IoT World!"

  // indexOf(): 위치 찾기
  int commaIdx = s.indexOf(',');
  Serial.println("',' 위치: " + String(commaIdx)); // 5

  // substring(): 부분 문자열
  String word = s.substring(0, commaIdx);
  Serial.println("substring(0, comma): " + word);  // "Hello"

  // startsWith(): 접두어 확인
  Serial.println("startsWith Hello: " + String(s.startsWith("Hello"))); // 1(true)
  Serial.println("startsWith IoT  : " + String(s.startsWith("IoT")));   // 0(false)

  // replace(): 치환
  String s2 = s;
  s2.replace("IoT", "Arduino");
  Serial.println("replace 후: " + s2);             // "Hello, Arduino World!"

  // toInt() / toFloat()
  String numStr = "42";
  String fltStr = "3.14";
  int    n = numStr.toInt();
  float  f = fltStr.toFloat();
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

void loop() {}
*/


// ============================================================
// [기능 조립 가이드: String ↔ char 배열 변환]
// 시험 키워드: "MQTT publish", "c_str", "toCharArray", "char 배열"
//
// [1. INCLUDE]  없음
// [2. GLOBAL]   없음
// [3. FUNCTION] 없음
// [4. SETUP]    Serial.begin(115200); → 변환 테스트
// [5. LOOP]     비워둠
//
// [수정 조건] MQTT publish 적용:
//   간편: client.publish(topic, msg.c_str())
//   명시: msg.toCharArray(buf, msg.length()+1); client.publish(topic, buf)
// [수정 예시] 숫자→char[]:
//   sprintf(buf, "%.1f", temp);    // float → "25.6"
//   itoa(count, cbuf, 10);         // int   → "42"
// [주의] c_str() 반환 포인터는 String 객체 살아있는 동안만 유효
//        +1 필수: toCharArray(buf, str.length()+1)  — null 종단 공간
// ============================================================

// ================================================================
//  패턴 C — String ↔ char 배열 변환 (MQTT publish payload에 필요)
//  용도: MQTT client.publish(topic, payload) 는 char* 필요
//        String → char[] 변환 두 가지 방법 모두 수록
// ================================================================
// ================================================================
// [패턴 C 선택 조건]
// 이런 문제가 나오면 이 패턴을 선택:
//   1. "MQTT publish에 String 변수를 사용하라" → c_str() 또는 toCharArray() 필요
//   2. String ↔ char 배열 변환이 필요한 모든 상황
// 활성화 방법:
//   1. 위 활성 패턴 setup()/loop() 를 /* */ 로 감싸 비활성화
//   2. 이 패턴의 /* 와 */ 를 제거해 활성화
// [수정 예시] MQTT publish: client.publish("topic", msg.c_str())
//            또는 msg.toCharArray(buf, msg.length()+1); client.publish("topic", buf)
// ================================================================
/*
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

void loop() {}
*/
