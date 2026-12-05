/*
 * ==================================================================
 * 코드명   : S01_P2_PotPWMMenu
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET01 문제 2
 * 구현 기능: 시리얼 메뉴로 아날로그 입력(A0) → LED 밝기(PWM) 제어 모드 선택
 *            0 = LED 끄기(모드 정지) / 1 = 연속 모드(A0 값 그대로 PWM 0~1023)
 *            2 = 단계 모드(A0를 4단계로 나눠 PWM 0, 341, 682, 1023) / 3 = 온도 모드(TMP36 온도 구간별 단계)
 *            ? = 현재 모드·값 1회 출력.  모드 1~3 에서는 500ms마다 "A0=512 PWM=512" 형식으로 출력
 * 장/주차  : 6장 아날로그 입력 / 6주 + 7장 아날로그 출력(PWM) / 7주 + 1장 시리얼
 * 출처     : 자체 작성 — SET01/PROBLEM.md. TMP36 환산식은 교재 6장(T = V*100 - 50), PWM은 교재 7장 analogWrite
 * 준비 부품: NodeMCU 1, 가변저항 10kΩ 1 (또는 TMP36 1), LED 1 + 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  : 가변저항 가운데-A0, 양끝-3V3/GND  (모드 3 시험 시 TMP36 가운데-A0, 왼쪽-3V3, 오른쪽-GND 로 교체)
 *            LED 긴 다리(+)-220Ω-D5(GPIO14), 짧은 다리-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 1  /  2  /  3  /  0  /  ?
 * 예상 출력: [메뉴] 0:OFF 1:연속 2:단계 3:온도 ?:상태
 *            MODE=1 (연속)           → A0=512 PWM=512
 *            MODE=2 (단계)           → A0=700 LEVEL=2 PWM=682
 *            MODE=3 (온도)           → TEMP=24.3C LEVEL=1 PWM=341
 *            MODE=0 (OFF)            → LED OFF
 *            (그 외 입력)            → 잘못된 입력: abc
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED_PIN, 출력 주기, 단계 수, 온도 경계값
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define LED_PIN D5                          // 외부 LED (PWM)
#define ANALOG_PIN A0                       // 가변저항 / TMP36
const unsigned long PRINT_INTERVAL = 500;   // 출력 주기(ms)
const int LEVELS = 4;                       // 단계 모드 단계 수 (0~3)
const float TEMP_T1 = 20.0;                 // 온도 모드 경계: < T1 → 0단계
const float TEMP_T2 = 25.0;                 //   T1~T2 → 1단계
const float TEMP_T3 = 30.0;                 //   T2~T3 → 2단계, ≥ T3 → 3단계
// ===== [수정 구간 끝] =====

int mode = 0;                     // 현재 모드 (0~3)
unsigned long lastTime = 0;       // 마지막 출력 시각

// 메뉴 출력
void printMenu() {
  Serial.println("[메뉴] 0:OFF 1:연속 2:단계 3:온도 ?:상태");
}

// 단계(0~LEVELS-1) → PWM 값 (0 ~ 1023 균등)
int levelToPWM(int level) {
  return level * 1023 / (LEVELS - 1);
}

// A0 값 → 단계 (0 ~ LEVELS-1)
int adcToLevel(int adc) {
  int level = adc * LEVELS / 1024;      // 0~1023 → 0~3
  if (level > LEVELS - 1) level = LEVELS - 1;
  return level;
}

// TMP36 온도(℃) 계산 (교재 6장: 10mV/℃, 0.5V = 0℃)
float readTMP36() {
  int adc = analogRead(ANALOG_PIN);
  float voltage = adc * 3.3 / 1023.0;
  return voltage * 100.0 - 50.0;
}

// 온도 → 단계
int tempToLevel(float t) {
  if (t < TEMP_T1) return 0;
  if (t < TEMP_T2) return 1;
  if (t < TEMP_T3) return 2;
  return 3;
}

// 현재 모드에 맞게 LED 갱신 + 한 줄 출력
void updateOutput() {
  if (mode == 0) {
    analogWrite(LED_PIN, 0);
    Serial.println("LED OFF");
  } else if (mode == 1) {
    int adc = analogRead(ANALOG_PIN);
    analogWrite(LED_PIN, adc);                              // 0~1023 그대로
    Serial.println("A0=" + String(adc) + " PWM=" + String(adc));
  } else if (mode == 2) {
    int adc = analogRead(ANALOG_PIN);
    int level = adcToLevel(adc);
    int pwm = levelToPWM(level);
    analogWrite(LED_PIN, pwm);
    Serial.println("A0=" + String(adc) + " LEVEL=" + String(level) + " PWM=" + String(pwm));
  } else if (mode == 3) {
    float t = readTMP36();
    int level = tempToLevel(t);
    int pwm = levelToPWM(level);
    analogWrite(LED_PIN, pwm);
    Serial.println("TEMP=" + String(t, 1) + "C LEVEL=" + String(level) + " PWM=" + String(pwm));
  }
}

void setup() {
  Serial.begin(115200);
  analogWriteRange(1023);          // 코어 3.x 기본 255 → 1023으로 통일
  pinMode(LED_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);
  delay(200);
  Serial.println();
  printMenu();
}

void loop() {
  // 1) 메뉴 입력
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) processCommand(cmd);
  }

  // 2) 모드 1~3: 주기 출력
  if (mode != 0 && millis() - lastTime >= PRINT_INTERVAL) {
    lastTime = millis();
    updateOutput();
  }
}

// ===== [시험 수정 구간: 명령 처리] =====
// 메뉴 명령 처리
void processCommand(String cmd) {
  if (cmd == "0") {
    mode = 0;
    Serial.println("MODE=0 (OFF)");
    updateOutput();
  } else if (cmd == "1") {
    mode = 1;
    Serial.println("MODE=1 (연속)");
  } else if (cmd == "2") {
    mode = 2;
    Serial.println("MODE=2 (단계)");
  } else if (cmd == "3") {
    mode = 3;
    Serial.println("MODE=3 (온도)");
  } else if (cmd == "?") {
    Serial.print("현재 MODE=" + String(mode) + " : ");
    updateOutput();
  } else {
    Serial.println("잘못된 입력: " + cmd);
    printMenu();
  }
}
// ===== [수정 구간 끝] =====
