/*
 * ==================================================================
 * 코드명   : T04_X2_Serial_StepNamedAuto
 * 분류     : [자체] 과제 4주(2) 응용 — 명령 확장판 (N칸 이동, 색 직접 지정, 자동 순환, 상태 조회)
 * 구현 기능: 기본 Up/Down 에 더해
 *              Up 3 / Down 2   : N칸 한꺼번에 이동
 *              Set 2 / Set RED : 상태 번호(0~4) 또는 색 이름(OFF/RED/GREEN/BLUE/WHITE)으로 바로 지정
 *              Auto Up / Auto Down : AUTO_INTERVAL마다 자동 순환,  Stop : 정지
 *              Status          : 현재 색 출력
 * 장/주차  : 4장 디지털 출력 / 과제 4주(2) 응용
 * 출처     : survey/TASKS.md 4.png (자체 확장)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: Up 3 / Set GREEN / Set 4 / Auto Down / Stop / Status
 * 예상 출력: > Up 3 → [Text Log] 파란색 / > Set GREEN → [Text Log] 초록색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, AUTO_INTERVAL, 색 수(NUM_COLORS)
 * 원본 대비: 자체 응용
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const unsigned long AUTO_INTERVAL = 1000; // 자동 순환 간격(ms)
#define NUM_COLORS 5
String color[NUM_COLORS] = {"끄기", "빨간색", "초록색", "파란색", "백색"};
String colorCode[NUM_COLORS] = {"OFF", "RED", "GREEN", "BLUE", "WHITE"};
// ===== [수정 구간 끝] =====

int colorIndex = 0;
int autoDir = 0;
unsigned long lastTime = 0;

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
  Serial.println("[Text Log] " + color[Num]);
}

// 상태 번호로 바로 지정
void setColor(int n) {
  colorIndex = n;
  RGBLED_Display(colorIndex);
}

// n칸 이동 (음수면 뒤로)
void stepColor(int n) {
  colorIndex = ((colorIndex + n) % NUM_COLORS + NUM_COLORS) % NUM_COLORS;
  RGBLED_Display(colorIndex);
}

// ===== [시험 수정 구간: 명령 처리] =====
void processCmd(String cmd) {
  String head = cmd;           // 첫 단어
  String arg = "";             // 공백 뒤 인자
  int sp = cmd.indexOf(' ');
  if (sp > 0) { head = cmd.substring(0, sp); arg = cmd.substring(sp + 1); arg.trim(); }

  int n = (arg.length() > 0) ? arg.toInt() : 1;   // 칸 수 (없으면 1)
  if (head.equalsIgnoreCase("Up"))        { autoDir = 0; stepColor(n); }
  else if (head.equalsIgnoreCase("Down")) { autoDir = 0; stepColor(-n); }
  else if (head.equalsIgnoreCase("Set")) {
    autoDir = 0;
    for (int i = 0; i < NUM_COLORS; i++) {                 // 색 이름으로 지정
      if (arg.equalsIgnoreCase(colorCode[i])) { setColor(i); return; }
    }
    if (arg.length() == 1 && isDigit(arg.charAt(0)) && arg.toInt() < NUM_COLORS) setColor(arg.toInt());
    else Serial.println("Set 뒤에 0~" + String(NUM_COLORS - 1) + " 또는 OFF/RED/GREEN/BLUE/WHITE");
  }
  else if (head.equalsIgnoreCase("Auto")) {
    autoDir = arg.equalsIgnoreCase("Down") ? -1 : 1;
    lastTime = millis();
    Serial.println(autoDir > 0 ? "자동 순환 시작 (Up)" : "자동 순환 시작 (Down)");
  }
  else if (head.equalsIgnoreCase("Stop"))   { autoDir = 0; Serial.println("자동 순환 정지"); }
  else if (head.equalsIgnoreCase("Status")) { Serial.println("현재 색: " + color[colorIndex] + " (" + String(colorIndex) + ")"); }
  else Serial.println("명령: Up [n] / Down [n] / Set <번호|색> / Auto Up|Down / Stop / Status");
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  setColor(0);
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) { Serial.println("> " + cmd); processCmd(cmd); }
  }
  if (autoDir != 0 && millis() - lastTime >= AUTO_INTERVAL) {
    lastTime = millis();
    stepColor(autoDir);
  }
}
