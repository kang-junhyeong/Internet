/*
 * ==================================================================
 * 코드명   : CH01_X10_CmdTable_Invalid
 * 분류     : [자체] 보충 — 텍스트 명령 처리 + 잘못된 명령 처리 + 한 줄 여러 명령(';')
 * 구현 기능: "LED ON", "LED OFF", "BLINK 3", "STATUS", "HELP" 명령을 정확히 비교(==)해 실행.
 *            대소문자 무시, 앞뒤 공백 무시. 인자 누락/범위 오류/모르는 명령은 ERROR 출력.
 *            "LED ON; BLINK 2; STATUS" 처럼 ';' 로 이어 쓴 여러 명령을 차례로 실행.
 *            ※ 교재 실험 4-3 은 indexOf("LED ON") 로 포함 여부만 봄 → "XLED ONX" 도 통과.
 *              여기서는 == 비교로 정확히 일치할 때만 실행.
 * 장/주차  : 1장 시리얼 응용 / 4장 시리얼 LED 제어 확장
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED D4(부논리)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: led on   /  BLINK 3   /  LED ON; BLINK 2; STATUS   /  BLINK   /  BLINK 99   /  FOO
 * 예상 출력: OK: LED ON / OK: BLINK 3회 / ... / ERROR: BLINK 횟수 필요 / ERROR: 횟수 범위 1~10 / ERROR: 알 수 없는 명령 'FOO' (HELP 입력)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 명령 구분 문자, 범위
 *            [시험 수정 구간: 명령 처리] 검색 → 명령 추가
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char CMD_SEP = ';';        // 한 줄에 여러 명령 구분 문자
const int BLINK_MAX = 10;        // BLINK 최대 횟수
#define LED_PIN LED_BUILTIN      // 온보드 LED (부논리)
// ===== [수정 구간 끝] =====

String rcvString = "";
bool ledState = false;           // 현재 LED 상태 (true=켜짐)

// LED 켜기/끄기 (부논리 반영)
void setLed(bool on) {
  ledState = on;
  digitalWrite(LED_PIN, on ? LOW : HIGH);
}

// 명령 목록 출력
void printHelp() {
  Serial.println("명령: LED ON | LED OFF | BLINK n(1~" + String(BLINK_MAX) + ") | STATUS | HELP");
}

// 명령 하나 실행 (이미 대문자·trim 된 상태)
void executeCommand(String cmd) {
  // 첫 단어(명령)와 나머지(인자) 분리
  int sp = cmd.indexOf(' ');
  String name = (sp == -1) ? cmd : cmd.substring(0, sp);
  String arg  = (sp == -1) ? ""  : cmd.substring(sp + 1);
  arg.trim();

  // ===== [시험 수정 구간: 명령 처리] =====
  if (name == "LED") {
    if (arg == "ON")       { setLed(true);  Serial.println("OK: LED ON"); }
    else if (arg == "OFF") { setLed(false); Serial.println("OK: LED OFF"); }
    else if (arg == "")    Serial.println("ERROR: LED 뒤에 ON/OFF 필요");
    else                   Serial.println("ERROR: LED 값 '" + arg + "' 잘못됨 (ON/OFF)");
  }
  else if (name == "BLINK") {
    if (arg == "") { Serial.println("ERROR: BLINK 횟수 필요"); return; }
    int n = arg.toInt();
    if (n < 1 || n > BLINK_MAX) { Serial.println("ERROR: 횟수 범위 1~" + String(BLINK_MAX)); return; }
    for (int i = 0; i < n; i++) { setLed(true); delay(200); setLed(false); delay(200); }
    Serial.println("OK: BLINK " + String(n) + "회");
  }
  else if (name == "STATUS" && arg == "") {
    Serial.println("STATUS: LED " + String(ledState ? "ON" : "OFF") + ", 가동 " + String(millis() / 1000) + "초");
  }
  else if (name == "HELP" && arg == "") {
    printHelp();
  }
  else {
    Serial.println("ERROR: 알 수 없는 명령 '" + cmd + "' (HELP 입력)");
  }
  // ===== [명령 처리 끝] =====
}

// 한 줄을 ';' 로 나눠 각 명령 실행
void processLine(String line) {
  int from = 0;
  while (from <= (int)line.length()) {
    int pos = line.indexOf(CMD_SEP, from);
    if (pos == -1) pos = line.length();
    String cmd = line.substring(from, pos);
    cmd.trim();
    cmd.toUpperCase();            // 대소문자 무시
    if (cmd.length() > 0) executeCommand(cmd);
    from = pos + 1;
  }
}

// 1회 실행: 핀 설정, 도움말
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  setLed(false);
  Serial.println();
  printHelp();
}

// 무한 반복: 한 줄 받아 처리
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    if (rcvString.length() > 0) processLine(rcvString);
  }
}
