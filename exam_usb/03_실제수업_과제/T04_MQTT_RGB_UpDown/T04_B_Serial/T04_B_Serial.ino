/*
 * ==================================================================
 * 코드명   : T04_B_Serial
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 4주(2)를 MQTT 대신 시리얼 모니터 입출력으로 (오프라인판)
 * 구현 기능: 시리얼 모니터에서 Up 입력 → 끄기→빨간색→초록색→파란색→백색→끄기… 한 칸 앞으로,
 *            Down 입력 → 한 칸 뒤로. 현재 색을 "[Text Log] 색" 으로 출력(앱 Text Log 대체).
 *            AUTO_MODE=true 면 Up/Down 으로 방향만 정하고 1초마다 자동 순환, Stop 으로 정지.
 * 장/주차  : 4장 디지털 출력 / 과제 4주(2)
 * 출처     : survey/TASKS.md 4.png, original_code/CH04/CH04-05_SerialRGBCtrl_book.txt(시리얼 구조)
 * 준비 부품: NodeMCU 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: Up / Down / up / DOWN / (AUTO_MODE일 때) Stop
 * 예상 출력: > Up → RGB LED : 빨간색 → [Text Log] 빨간색
 *            > Down → RGB LED : 끄기 → [Text Log] 끄기 / > Down → [Text Log] 백색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 명령 문자열, AUTO_MODE, AUTO_INTERVAL
 * 원본 대비: 과제 원문의 MQTT 입력·Text Log 출력을 Serial 입출력으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int rLedPin = 5; // D1 빨간색
const int gLedPin = 4; // D2 초록색
const int bLedPin = 0; // D3 파란색
const String CMD_UP = "Up";       // 대소문자 무시
const String CMD_DOWN = "Down";
const String CMD_STOP = "Stop";
const boolean AUTO_MODE = false;          // true: 방향 선택 후 자동 순환
const unsigned long AUTO_INTERVAL = 1000; // 자동 순환 간격(ms)
// ===== [수정 구간 끝] =====

String color[] = {"끄기", "빨간색", "초록색", "파란색", "백색"}; // 상태 0~4 색 이름
int colorIndex = 0;          // 현재 색 상태
int autoDir = 0;             // 자동 순환 방향
unsigned long lastTime = 0;  // 자동 순환 마지막 변경 시각

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:파란색, 4:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 4 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
  Serial.println("RGB LED : " + color[Num]);
}

// 색 상태 이동 → 표시 → Text Log 대체 출력
void stepColor(int dir) {
  colorIndex = (colorIndex + dir + 5) % 5;
  RGBLED_Display(colorIndex);
  Serial.println("[Text Log] " + color[colorIndex]);
}

void setup() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  Serial.begin(115200);
  RGBLED_Display(0);
  Serial.println("\n=== 과제 4주(2) 시리얼판: Up / Down 입력 (줄 끝 '새 줄') ===");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim(); // '\r' 제거
    if (cmd.length() > 0) {
      Serial.println("> " + cmd);
      // ===== [시험 수정 구간: 명령 처리] =====
      int dir = 0;
      if (cmd.equalsIgnoreCase(CMD_UP)) dir = 1;
      else if (cmd.equalsIgnoreCase(CMD_DOWN)) dir = -1;
      else if (cmd.equalsIgnoreCase(CMD_STOP)) { autoDir = 0; Serial.println("자동 순환 정지"); }
      else Serial.println("알 수 없는 명령 (Up/Down)");
      if (dir != 0) {
        if (AUTO_MODE) { autoDir = dir; lastTime = millis(); }
        stepColor(dir);
      }
      // ===== [명령 처리 끝] =====
    }
  }

  if (AUTO_MODE && autoDir != 0 && millis() - lastTime >= AUTO_INTERVAL) {
    lastTime = millis();
    stepColor(autoDir);
  }
}
