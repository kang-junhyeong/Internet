/*
 * ==================================================================
 * 코드명   : CH12_X06_FrameParser_MultiFrame
 * 분류     : [자체] 보충 — "!센서명@값#" 문자 단위(상태) 파서: 한 줄 여러 프레임 + 무효 프레임 보고
 * 구현 기능: 한 글자씩 받아 '!' 에서 프레임 시작, '#' 에서 프레임 완성 → processFrame(이름, 값)
 *            - 한 줄에 여러 프레임: !LED@ON#!LEDPWM@100#!GET@dhtTEMP#  → 3개 모두 처리
 *            - 줄바꿈이 없어도 동작 (스마트폰 BT 앱처럼 줄 끝 없이 보내는 경우)
 *            - 프레임 사이 쓰레기 문자 무시하고 보고, '#' 없이 새 '!' 가 오면 앞 프레임 무효 보고,
 *              줄이 끝났는데 '#' 가 없으면 무효 보고, 너무 길면 무효 보고
 *            - 부팅 시 자체 시험 문자열(RUN_SELF_TEST)을 넣어 파서 동작을 바로 확인
 * 장/주차  : 12장 시리얼 통신 / 과제 13주(1) 대비
 * 출처     : 자체 작성. 프레임 표: task/13.png (survey/TASKS.md 13.png 절)
 * 준비 부품: NodeMCU 1, LED 1, 1KΩ 1 (LED 없이도 시리얼 출력으로 확인 가능)
 * 라이브러리: 없음
 * 핀 연결  : LED D5(GPIO14) - 1K - GND
 * 시리얼   : 115200 bps, 줄 끝 아무거나 ("No line ending" 도 가능)
 * 입력 예시: !LED@ON#!LEDPWM@100#xx!GET@dhtHUMI#
 * 예상 출력: [프레임] LED / ON → LED ON
 *            [프레임] LEDPWM / 100 → PWM 100
 *            [무시] 프레임 밖 문자: xx
 *            [프레임] GET / dhtHUMI → 응답 !dhtHUMI@40.0#
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 시작/구분/종료 문자, 핀, 최대 길이, 자체 시험 on/off
 *            (교재 형식 "@이름#값!" 로 바꾸려면 START_CH='@', SEP_CH='#', END_CH='!')
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char START_CH = '!';         // 시작문자
const char SEP_CH   = '@';         // 구분자
const char END_CH   = '#';         // 종료문자
#define LED_PIN D5                 // 외부 LED
const int PWM_MAX = 1023;          // LEDPWM 최대값
const unsigned int MAX_LEN = 40;   // 프레임 내용 최대 길이 (넘으면 무효)
const bool RUN_SELF_TEST = true;   // 부팅 시 자체 시험 실행
const long SERIAL_BAUD = 115200;
// ===== [수정 구간 끝] =====

String rxBuf = "";      // 시작문자 뒤 ~ 종료문자 전 내용
bool inFrame = false;   // 프레임 수신 중인지
String junk = "";       // 프레임 밖에서 들어온 문자 (보고용)

// 문자열이 0 이상의 정수로만 되어 있는지 검사
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// 무효 프레임 보고
void reportInvalid(String what, String reason) {
  Serial.println("[무효] " + what + " : " + reason);
}

// 프레임 밖 문자 보고 후 비우기
void flushJunk() {
  junk.trim();
  if (junk.length() > 0) Serial.println("[무시] 프레임 밖 문자: " + junk);
  junk = "";
}

// 센서명/값에 따라 실행
void processFrame(String name, String value) {
  Serial.print("[프레임] " + name + " / " + value);
  // ===== [시험 수정 구간: 명령 처리] =====
  if (name == "LED") {
    if (value == "ON")       { digitalWrite(LED_PIN, HIGH); Serial.println(" → LED ON"); }
    else if (value == "OFF") { digitalWrite(LED_PIN, LOW);  Serial.println(" → LED OFF"); }
    else { Serial.println(); reportInvalid(name + "@" + value, "LED 값은 ON/OFF"); }
  }
  else if (name == "LEDPWM") {
    if (!isNumber(value) || value.toInt() > PWM_MAX) {
      Serial.println(); reportInvalid(name + "@" + value, "LEDPWM 값은 0~" + String(PWM_MAX));
      return;
    }
    analogWrite(LED_PIN, value.toInt());
    Serial.println(" → PWM " + value);
  }
  else if (name == "GET") {
    String val = "";
    if (value == "dhtTEMP") val = "25.0";       // 더미값 (실제 DHT22 는 CH13_X02)
    else if (value == "dhtHUMI") val = "40.0";
    if (val == "") { Serial.println(); reportInvalid(name + "@" + value, "GET 대상 알 수 없음"); return; }
    Serial.println(" → 응답 " + String(START_CH) + value + SEP_CH + val + END_CH);
  }
  else {
    Serial.println(); reportInvalid(name + "@" + value, "알 수 없는 센서명");
  }
  // ===== [명령 처리 끝] =====
}

// 완성된 프레임 내용("이름@값")을 분리
void handleBody(String body) {
  int sep = body.indexOf(SEP_CH);
  String whole = String(START_CH) + body + END_CH;
  if (sep < 0)                         { reportInvalid(whole, String("구분자 '") + SEP_CH + "' 없음"); return; }
  if (sep == 0)                        { reportInvalid(whole, "센서명 비어 있음"); return; }
  if (sep == (int)body.length() - 1)   { reportInvalid(whole, "값 비어 있음"); return; }
  String name = body.substring(0, sep);
  String value = body.substring(sep + 1);
  name.trim();
  value.trim();
  processFrame(name, value);
}

// 한 글자씩 넣는 상태 파서 (Serial, BT, LoRa 어디서 온 글자든 이 함수에 넣으면 됨)
void feedChar(char c) {
  if (c == START_CH) {                       // 새 프레임 시작
    if (inFrame) reportInvalid(String(START_CH) + rxBuf, String("종료문자 '") + END_CH + "' 없이 새 프레임 시작");
    flushJunk();
    inFrame = true;
    rxBuf = "";
    return;
  }
  if (c == '\r' || c == '\n') {              // 줄 끝
    if (inFrame) reportInvalid(String(START_CH) + rxBuf, String("줄 끝까지 종료문자 '") + END_CH + "' 없음");
    inFrame = false;
    rxBuf = "";
    flushJunk();
    return;
  }
  if (!inFrame) {                            // 프레임 밖
    if (c == END_CH) { flushJunk(); reportInvalid(String(END_CH), String("시작문자 '") + START_CH + "' 없이 종료문자"); }
    else junk += c;
    return;
  }
  if (c == END_CH) {                         // 프레임 완성
    inFrame = false;
    handleBody(rxBuf);
    rxBuf = "";
    return;
  }
  rxBuf += c;                                // 내용 누적
  if (rxBuf.length() > MAX_LEN) {
    reportInvalid(String(START_CH) + rxBuf.substring(0, 10) + "...", "프레임이 너무 김(" + String(MAX_LEN) + "자 초과)");
    inFrame = false;
    rxBuf = "";
  }
}

// 시험용: 문자열 전체를 feedChar 에 넣기
void feedString(String s) {
  for (unsigned int i = 0; i < s.length(); i++) feedChar(s.charAt(i));
}

// 부팅 시 자체 시험
void selfTest() {
  Serial.println("===== 자체 시험 시작 =====");
  const char* tests[] = {
    "!LED@ON#!LEDPWM@512#!GET@dhtTEMP#\n",   // 정상 3개 연속
    "xx!LED@OFF#yy\n",                        // 앞뒤 쓰레기
    "!LED@ON\n",                              // 종료문자 없음
    "LED@ON#\n",                              // 시작문자 없음
    "!LEDON#\n",                              // 구분자 없음
    "!@ON#\n",                                // 센서명 없음
    "!LED@#\n",                               // 값 없음
    "!LEDPWM@2000#\n",                        // 범위 초과
    "!LEDPWM@abc#\n",                         // 숫자 아님
    "!LED@ON!LED@OFF#\n",                     // 앞 프레임 종료 누락
    "!FAN@ON#\n"                              // 알 수 없는 센서명
  };
  int n = sizeof(tests) / sizeof(tests[0]);
  for (int i = 0; i < n; i++) {
    String t = tests[i];
    t.trim();
    Serial.println("--- 입력: " + t);
    feedString(tests[i]);
  }
  digitalWrite(LED_PIN, LOW);
  Serial.println("===== 자체 시험 끝 — 이제 시리얼 모니터에 직접 입력 =====");
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  analogWriteRange(PWM_MAX);   // PWM 0~1023
  delay(200);
  Serial.println();
  if (RUN_SELF_TEST) selfTest();
}

void loop() {
  while (Serial.available()) {
    feedChar((char)Serial.read());
  }
}
