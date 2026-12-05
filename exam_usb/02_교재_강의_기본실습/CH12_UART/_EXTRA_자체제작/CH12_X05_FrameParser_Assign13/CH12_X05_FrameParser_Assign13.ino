/*
 * ==================================================================
 * 코드명   : CH12_X05_FrameParser_Assign13
 * 분류     : [자체] 보충 — 과제 13주 형식 "!센서명@값#" 한 줄 프레임 파서 + 오류 보고
 * 구현 기능: 시리얼 모니터 한 줄 = 프레임 하나. 형식 검사 후 센서명/값 분리하여 실행
 *            !LED@ON#  !LED@OFF#  → 외부 LED 켜기/끄기
 *            !LEDPWM@0~1023#      → LED 밝기 (analogWriteRange(1023))
 *            !GET@dhtTEMP#  !GET@dhtHUMI#  → 응답 !dhtTEMP@25.0#  (이 스케치는 더미값; 실제 DHT22 는 CH13_X02)
 *            형식이 틀리면 "[무효] 이유" 출력 (시작문자 없음 / '@' 없음 / '#' 없음 / 이름·값 비어 있음 /
 *            순서 오류 / 값 범위 오류 / 알 수 없는 센서명)
 * 장/주차  : 12장 시리얼 통신(교재 12-5 프레임 파서 응용) / 과제 13주(1)
 * 출처     : 자체 작성. 프레임 표: task/13.png (survey/TASKS.md 13.png 절)
 *            교재 실험 12-5 의 indexOf + substring 방식을 기호만 바꿔 적용 (교재: '@'시작 '#'구분 '!'종료)
 * 준비 부품: NodeMCU 1, LED 1, 1KΩ 1
 * 라이브러리: 없음
 * 핀 연결  : LED D5(GPIO14) - 1K - GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) 또는 "Both NL & CR" (trim 처리)
 * 입력 예시: !LED@ON#   !LEDPWM@512#   !GET@dhtTEMP#   LED@ON#   !LED@ON
 * 예상 출력: [프레임] 센서명=LED 값=ON → LED ON
 *            [프레임] 센서명=GET 값=dhtTEMP → 응답 !dhtTEMP@25.0#
 *            [무효] LED@ON# : 시작문자 '!' 없음
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 시작/구분/종료 문자, 핀, PWM 최대값
 *            (교재 형식으로 바꾸려면 START_CH='@', SEP_CH='#', END_CH='!')
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 *
 * [참고] 한 줄에 프레임 여러 개(!LED@ON#!LEDPWM@100#), 줄바꿈 없는 BT 입력은 CH12_X06 사용.
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char START_CH = '!';      // 시작문자
const char SEP_CH   = '@';      // 구분자
const char END_CH   = '#';      // 종료문자
#define LED_PIN D5              // 외부 LED (정논리)
const int PWM_MAX = 1023;       // LEDPWM 최대값
const long SERIAL_BAUD = 115200;
// ===== [수정 구간 끝] =====

// 문자열이 0 이상의 정수로만 되어 있는지 검사 (toInt 는 "abc" 도 0 을 돌려주므로)
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}

// 프레임 형식 검사: 정상이면 "" , 오류면 이유 문자열
String checkFrame(String f) {
  if (f.length() == 0) return "빈 문자열";
  if (f.charAt(0) != START_CH) return String("시작문자 '") + START_CH + "' 없음";
  int sep = f.indexOf(SEP_CH);
  int end = f.indexOf(END_CH);
  if (sep < 0) return String("구분자 '") + SEP_CH + "' 없음";
  if (end < 0) return String("종료문자 '") + END_CH + "' 없음";
  if (end < sep) return "순서 오류 (종료문자가 구분자보다 앞)";
  if (end != (int)f.length() - 1) return "종료문자 뒤에 문자가 더 있음 (여러 프레임은 CH12_X06 사용)";
  if (sep == 1) return "센서명 비어 있음";
  if (end == sep + 1) return "값 비어 있음";
  return "";
}

// GET 요청 응답 (더미값). 응답 형식 !이름@값#
void sendGetResponse(String what) {
  String val;
  if (what == "dhtTEMP") val = "25.0";       // 더미 온도
  else if (what == "dhtHUMI") val = "40.0";  // 더미 습도
  else {
    Serial.println("[무효] GET 대상 알 수 없음: " + what);
    return;
  }
  String resp = String(START_CH) + what + SEP_CH + val + END_CH;
  Serial.println("        → 응답 " + resp);
}

// 센서명/값에 따라 실행
void processFrame(String name, String value) {
  Serial.print("[프레임] 센서명=" + name + " 값=" + value);
  // ===== [시험 수정 구간: 명령 처리] =====
  if (name == "LED") {
    if (value == "ON")       { digitalWrite(LED_PIN, HIGH); Serial.println(" → LED ON"); }
    else if (value == "OFF") { digitalWrite(LED_PIN, LOW);  Serial.println(" → LED OFF"); }
    else Serial.println("\n[무효] LED 값은 ON 또는 OFF");
  }
  else if (name == "LEDPWM") {
    if (!isNumber(value)) { Serial.println("\n[무효] LEDPWM 값이 숫자가 아님"); return; }
    int duty = value.toInt();
    if (duty > PWM_MAX) { Serial.println("\n[무효] LEDPWM 범위 0~" + String(PWM_MAX)); return; }
    analogWrite(LED_PIN, duty);
    Serial.println(" → PWM " + String(duty));
  }
  else if (name == "GET") {
    Serial.println();
    sendGetResponse(value);
  }
  else {
    Serial.println("\n[무효] 알 수 없는 센서명: " + name);
  }
  // ===== [명령 처리 끝] =====
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  analogWriteRange(PWM_MAX);   // PWM 0~1023 (코어 3.x 기본은 255)
  Serial.println();
  Serial.println("프레임 파서 준비: !LED@ON#  !LED@OFF#  !LEDPWM@512#  !GET@dhtTEMP#  !GET@dhtHUMI#");
}

void loop() {
  if (Serial.available()) {
    String frameStr = Serial.readStringUntil('\n');
    frameStr.trim();                              // '\r', 공백 제거
    if (frameStr.length() == 0) return;

    String err = checkFrame(frameStr);
    if (err != "") {
      Serial.println("[무효] " + frameStr + " : " + err);
      return;
    }
    // 시작문자 다음 ~ 구분자 전 = 센서명, 구분자 다음 ~ 종료문자 전 = 값
    String sensorName  = frameStr.substring(1, frameStr.indexOf(SEP_CH));
    String sensorValue = frameStr.substring(frameStr.indexOf(SEP_CH) + 1, frameStr.indexOf(END_CH));
    processFrame(sensorName, sensorValue);
  }
}
