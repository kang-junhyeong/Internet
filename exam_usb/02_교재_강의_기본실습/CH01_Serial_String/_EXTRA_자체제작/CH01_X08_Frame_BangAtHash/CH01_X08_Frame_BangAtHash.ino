/*
 * ==================================================================
 * 코드명   : CH01_X08_Frame_BangAtHash
 * 분류     : [자체] 보충 — 13주 과제 형식 "!센서명@값#" 프레임 파싱·응답
 * 구현 기능: 시리얼 한 줄의 "!명령@값#" 프레임 처리 (13주 BT 과제와 같은 프레임 구조, 시리얼로 연습)
 *            !LED@ON# / !LED@OFF#   → 온보드 LED 켜기/끄기, 응답 !LED@ON#
 *            !LEDPWM@0~1023#        → D5 PWM 밝기, 응답 !LEDPWM@값#
 *            !GET@dhtTEMP#          → 응답 !dhtTEMP@VALUE#   (DHT 미연결: 시험용 가짜 값, 아래 주석 참고)
 *            !GET@dhtHUMI#          → 응답 !dhtHUMI@VALUE#
 *            잘못된 명령/값 → !ERR@사유#
 * 장/주차  : 1장 String 파싱 응용 / 12~13주 시리얼·BT (Serial → Serial3/LoRa 로 바꿔 사용)
 * 출처     : 자체 제작 (프레임 표: survey/TASKS.md 13주 과제 "!센서명@제어값#")
 * 준비 부품: NodeMCU 1, (선택) LED + 220Ω
 * 라이브러리: 없음 (실제 온습도 사용 시 DHT sensor library 추가 — 주석 참고)
 * 핀 연결  : 온보드 LED D4(부논리) / (선택) 외부 LED D5(GPIO14) - 220Ω - GND / (선택) DHT22 DATA-D7
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: !LED@ON#   /  !LEDPWM@512#   /  !GET@dhtTEMP#   /  !LED@ON#!GET@dhtHUMI#   /  !FOO@1#
 * 예상 출력: !LED@ON#  /  !LEDPWM@512#  /  !dhtTEMP@24.5#  /  (2개 응답)  /  !ERR@UNKNOWN_CMD#
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 프레임 문자, 핀, 가짜 센서 값
 *            [시험 수정 구간: 명령 처리] 검색 → 명령 추가, 실제 센서 읽기
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char START_CH  = '!';     // 시작 문자
const char MIDDLE_CH = '@';     // 구분 문자
const char END_CH    = '#';     // 종료 문자
#define LED_PIN   LED_BUILTIN   // 온보드 LED D4 (부논리)
#define PWM_PIN   D5            // 외부 LED (PWM)
float fakeTemp = 24.5;          // DHT 미연결 시 응답할 온도 (실제: dht.readTemperature())
float fakeHumi = 40.1;          // DHT 미연결 시 응답할 습도 (실제: dht.readHumidity())
// ===== [수정 구간 끝] =====

String rcvString = "";

// "!이름@값#" 형식으로 응답 송신
void sendFrame(String name, String value) {
  Serial.println(String(START_CH) + name + String(MIDDLE_CH) + value + String(END_CH));
}

// 명령 cmd 와 값 val 을 실행하고 응답 프레임 전송
void processCommand(String cmd, String val) {
  // ===== [시험 수정 구간: 명령 처리] =====
  if (cmd == "LED") {
    if (val == "ON")       { digitalWrite(LED_PIN, LOW);  sendFrame("LED", "ON"); }
    else if (val == "OFF") { digitalWrite(LED_PIN, HIGH); sendFrame("LED", "OFF"); }
    else sendFrame("ERR", "LED_VALUE");
  }
  else if (cmd == "LEDPWM") {
    int duty = val.toInt();
    // toInt()는 숫자가 아니면 0 → "0" 이 아닌데 0이면 형식 오류
    if ((duty == 0 && val != "0") || duty < 0 || duty > 1023) { sendFrame("ERR", "PWM_RANGE"); return; }
    analogWrite(PWM_PIN, duty);
    sendFrame("LEDPWM", String(duty));
  }
  else if (cmd == "GET") {
    // 실제 DHT22 사용 시: #include "DHT.h" / DHT dht(D7, DHT22); / setup에 dht.begin();
    //                    fakeTemp 대신 dht.readTemperature(), fakeHumi 대신 dht.readHumidity()
    if (val == "dhtTEMP")      sendFrame("dhtTEMP", String(fakeTemp, 1));
    else if (val == "dhtHUMI") sendFrame("dhtHUMI", String(fakeHumi, 1));
    else sendFrame("ERR", "GET_TARGET");
  }
  else {
    sendFrame("ERR", "UNKNOWN_CMD");
  }
  // ===== [명령 처리 끝] =====
}

// 한 줄 안의 모든 "!명령@값#" 프레임을 찾아 처리
void parseFrames(String msg) {
  int from = 0;
  bool found = false;
  while (true) {
    int startChP = msg.indexOf(START_CH, from);
    if (startChP == -1) break;
    int endChP = msg.indexOf(END_CH, startChP + 1);
    if (endChP == -1) { sendFrame("ERR", "NO_END"); break; }
    int middleChP = msg.indexOf(MIDDLE_CH, startChP + 1);
    found = true;
    if (middleChP == -1 || middleChP > endChP) {
      sendFrame("ERR", "NO_SEPARATOR");
    } else {
      String cmd = msg.substring(startChP + 1, middleChP);
      String val = msg.substring(middleChP + 1, endChP);
      cmd.trim(); val.trim();
      if (cmd.length() == 0 || val.length() == 0) sendFrame("ERR", "EMPTY");
      else processCommand(cmd, val);
    }
    from = endChP + 1;
  }
  if (!found) sendFrame("ERR", "NOT_FRAME");
}

// 1회 실행: 핀 설정, 안내 출력
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);   // 온보드 LED 끔
  pinMode(PWM_PIN, OUTPUT);
  analogWriteRange(1023);        // 코어 3.x 기본 255 → 1023 명시
  analogWrite(PWM_PIN, 0);
  Serial.println();
  Serial.println("프레임 입력: !LED@ON#  !LEDPWM@512#  !GET@dhtTEMP#  !GET@dhtHUMI#");
}

// 무한 반복: 한 줄 받아 프레임 처리
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    if (rcvString.length() > 0) parseFrames(rcvString);
  }
}
