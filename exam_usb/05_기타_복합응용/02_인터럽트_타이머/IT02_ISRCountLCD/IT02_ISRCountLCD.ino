/*
 * ==================================================================
 * 코드명   : IT02_ISRCountLCD
 * 분류     : [자체] 복합 응용 (교재 8장 외부 인터럽트 + 10장 I2C LCD 결합)
 * 구현 기능: 버튼(터치센서)을 누를 때마다 ISR 에서 카운트 증가 → I2C LCD 와 시리얼에 횟수 표시
 *            LCD 1행 "ISR Counter", 2행 "Count: n"
 *            시리얼 R 입력 → 카운트 0 으로 초기화
 * 장/주차  : 8장 인터럽트 + 10장 I2C LCD / 복합
 * 출처     : 자체 제작 (참고: CH10_03_LCDCounter(LCD 카운터), CH08_02_DoorInterrupt(플래그))
 * 준비 부품: NodeMCU 1, 터치센서 1 (또는 푸시버튼), I2C LCD 16x2(PCF8574, 0x27) 1
 * 라이브러리: Wire(코어 내장), LiquidCrystal I2C (Frank de Brabander)
 * 핀 연결  :
 *   | 부품      | 부품 핀   | NodeMCU                     |
 *   |-----------|-----------|-----------------------------|
 *   | I2C LCD   | VCC / GND | VIN(5V) / GND               |
 *   |           | SDA / SCL | D2 (GPIO4) / D1 (GPIO5)     |
 *   | 터치센서  | SIG       | D4 (GPIO2)                  |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (버튼 누름)  /  R
 * 예상 출력: LCD "ISR Counter" / "Count: 3"   시리얼 "인터럽트 카운트: 3"
 *            R → "카운트 초기화"
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LCD 주소(0x27/0x3F), 핀, PRESSED, DEBOUNCE_MS
 * 원본 대비: 해당 없음(자체 제작). LCD 는 ISR 이 아니라 loop 에서만 갱신 (I2C 는 ISR 에서 사용 금지)
 * 검수 수정: PRESSED 기본값 HIGH→LOW (교재 5장 [확정] IM120710023 터치센서는 터치 시 LOW. 기존 HIGH는 터치센서에서 반대로 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
LiquidCrystal_I2C lcd(0x27, 16, 2);   // 주소 0x27 (안 되면 0x3F), 16열 2행
const int buttonPin = 2;     // D4 터치센서/버튼
#define PRESSED LOW          // 터치센서(IM120710023, 터치=LOW) / 푸시버튼(핀-GND, 내부 풀업) 모두 LOW. 누르면 HIGH가 되는 입력만 HIGH
const unsigned long DEBOUNCE_MS = 200; // 채터링 무시 시간(ms)
// ===== [수정 구간 끝] =====

volatile unsigned long isrCount = 0;      // ISR 에서 증가하는 카운트
volatile boolean countFlag = true;        // 표시 갱신 필요 (처음 한 번 표시)
volatile unsigned long lastISRTime = 0;

// 버튼 ISR: 카운트 증가 + 플래그
void IRAM_ATTR buttonISR() {
  unsigned long now = millis();
  if (now - lastISRTime > DEBOUNCE_MS) {
    lastISRTime = now;
    isrCount++;
    countFlag = true;
  }
}

// LCD 한 줄 출력 (남는 칸은 공백으로 지워 잔상 제거)
void lcdPrintLine(int row, String text) {
  while (text.length() < 16) text += " ";
  lcd.setCursor(0, row);
  lcd.print(text);
}

void setup() {
  Serial.begin(115200);
  lcd.init();                // LCD 초기화
  lcd.backlight();           // 백라이트 켜기
  lcdPrintLine(0, "ISR Counter");

  if (PRESSED == LOW) pinMode(buttonPin, INPUT_PULLUP);
  else pinMode(buttonPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, (PRESSED == HIGH) ? RISING : FALLING);
  Serial.println();
  Serial.println("===== 인터럽트 카운트 → LCD (R: 초기화) =====");
}

void loop() {
  // 시리얼 R → 초기화
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString == "R") {
      noInterrupts();        // 카운트 바꾸는 동안 인터럽트 잠시 금지
      isrCount = 0;
      interrupts();
      countFlag = true;
      Serial.println("카운트 초기화");
    }
  }

  // 카운트가 바뀌었으면 표시
  if (countFlag) {
    countFlag = false;
    unsigned long c = isrCount;   // 복사해서 사용
    lcdPrintLine(1, "Count: " + String(c));
    Serial.println("인터럽트 카운트: " + String(c));
  }
}
