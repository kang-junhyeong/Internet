/*
 * ==================================================================
 * 코드명   : CH01_X07_Frame_AtHashBang
 * 분류     : [자체] 보충 — 교재 실험 1-4 형식 "@명령#값!" 프레임을 시리얼 입력으로 파싱·실행
 * 구현 기능: 시리얼 한 줄에서 '@'(시작) '#'(구분) '!'(종료) 프레임을 찾아 명령/값 분리 후 실행.
 *            한 줄에 여러 프레임("@LED#ON!@TMP#25!") 도 차례로 처리, 앞뒤 잡음 문자 무시.
 *            명령: LED(ON/OFF) → 온보드 LED, TMP(숫자) → 온도 값 출력·경고, PWM(0~1023) → D5 밝기
 *            순서가 틀리거나 값이 비면 오류 출력
 * 장/주차  : 1장 String 파싱 응용 (LoRa/BT 수신 프레임 처리에 그대로 사용)
 * 출처     : 자체 제작 (기반: 교재 p.35 실험 1-4 CH01_11_StringParse 의 indexOf/substring)
 * 준비 부품: NodeMCU 1, (선택) LED + 220Ω 저항
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED D4(부논리) / (선택) 외부 LED D5(GPIO14) - 220Ω - GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: @LED#ON!   /  @TMP#25!   /  xx@PWM#512!yy   /  @LED#OFF!@TMP#31!   /  @LED#!   /  @ABC#1!
 * 예상 출력: [프레임] 명령=LED 값=ON → 온보드 LED ON / [프레임] 명령=TMP 값=25 → 온도 25 / ... / 오류: 값 없음 / 오류: 알 수 없는 명령 ABC
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 시작/구분/종료 문자, 핀, 임계값
 *            [시험 수정 구간: 명령 처리] 검색 → 명령 추가
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char START_CH  = '@';     // 시작 문자
const char MIDDLE_CH = '#';     // 구분 문자
const char END_CH    = '!';     // 종료 문자
#define LED_PIN   LED_BUILTIN   // 온보드 LED D4 (부논리)
#define PWM_PIN   D5            // 외부 LED (PWM)
const int TMP_ALARM = 30;       // 온도 경고 기준
// ===== [수정 구간 끝] =====

String rcvString = "";

// 명령 cmd, 값 val 을 실행
void processCommand(String cmd, String val) {
  cmd.toUpperCase();   // 소문자 입력도 허용
  Serial.println("[프레임] 명령=" + cmd + " 값=" + val);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (cmd == "LED") {
    String v = val; v.toUpperCase();
    if (v == "ON")       { digitalWrite(LED_PIN, LOW);  Serial.println(" → 온보드 LED ON"); }
    else if (v == "OFF") { digitalWrite(LED_PIN, HIGH); Serial.println(" → 온보드 LED OFF"); }
    else Serial.println(" 오류: LED 값은 ON/OFF");
  }
  else if (cmd == "TMP") {
    int t = val.toInt();
    Serial.println(" → 온도 " + String(t) + (t >= TMP_ALARM ? " (경고: 기준 이상)" : ""));
  }
  else if (cmd == "PWM") {
    int duty = val.toInt();
    if (duty < 0 || duty > 1023) { Serial.println(" 오류: PWM 범위 0~1023"); return; }
    analogWrite(PWM_PIN, duty);
    Serial.println(" → D5 PWM " + String(duty));
  }
  else {
    Serial.println(" 오류: 알 수 없는 명령 " + cmd);
  }
  // ===== [명령 처리 끝] =====
}

// 한 줄 안의 모든 "@명령#값!" 프레임을 찾아 처리
void parseFrames(String msg) {
  int from = 0;
  bool found = false;
  while (true) {
    int startChP = msg.indexOf(START_CH, from);              // '@' 위치
    if (startChP == -1) break;
    int endChP = msg.indexOf(END_CH, startChP + 1);          // '!' 위치
    if (endChP == -1) { Serial.println("오류: 종료 문자 '" + String(END_CH) + "' 없음"); break; }
    int middleChP = msg.indexOf(MIDDLE_CH, startChP + 1);    // '#' 위치
    found = true;

    if (middleChP == -1 || middleChP > endChP) {             // 순서 검사: @ < # < !
      Serial.println("오류: 구분 문자 '" + String(MIDDLE_CH) + "' 없음 → " + msg.substring(startChP, endChP + 1));
    } else {
      String cmd = msg.substring(startChP + 1, middleChP);   // 명령
      String val = msg.substring(middleChP + 1, endChP);     // 값
      cmd.trim(); val.trim();
      if (cmd.length() == 0)      Serial.println("오류: 명령 없음");
      else if (val.length() == 0) Serial.println("오류: 값 없음 (" + cmd + ")");
      else processCommand(cmd, val);
    }
    from = endChP + 1;                                       // 다음 프레임 검색
  }
  if (!found) Serial.println("오류: 프레임 아님 (형식 @명령#값!) → " + msg);
}

// 1회 실행: 핀 설정, 안내 출력
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);   // 온보드 LED 끔
  pinMode(PWM_PIN, OUTPUT);
  analogWriteRange(1023);        // 코어 3.x 기본 255 → 1023 으로 명시
  analogWrite(PWM_PIN, 0);
  Serial.println();
  Serial.println("프레임 입력: @LED#ON!  @TMP#25!  @PWM#512!");
}

// 무한 반복: 한 줄 받아 프레임 파싱
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    if (rcvString.length() > 0) parseFrames(rcvString);
  }
}
