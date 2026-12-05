/*
 * ==================================================================
 * 코드명   : S07_P2_PIR_TickerLCD
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET07 문제2 [예상] (교재 실험 9-2 확장)
 * 구현 기능: PIR 움직임 감지(상승에지 하드웨어 인터럽트) → LED(D5) 켜고 Ticker 1초 카운트다운 10초 시작
 *            LCD 1행 "MOTION DETECT", 2행 "LED ON  10s" → 9s → ... → 0이 되면 LED 끄고 "LED OFF / Waiting..."
 *            카운트다운 중 다시 감지되면 10초로 재시작(재트리거), 감지 횟수 누적 표시
 *            시리얼 "T 5" 입력 → 유지 시간을 5초로 변경 (1~99)
 * 장/주차  : 8장 하드웨어 인터럽트 + 9장 타이머 인터럽트(Ticker) + 10장 I2C LCD / 9~11주
 * 출처     : 교재 실험 9-2 (02_교재_강의_기본실습/CH09_TimerInterrupt/CH09_02_PIRTicker10s) 구조 확장,
 *            교재 10장 LCD 사용법
 * 준비 부품: NodeMCU 1, PIR 센서(SEN0171) 1, LED 1 + 220Ω, I2C 문자 LCD 16x2(0x27) 1
 * 라이브러리: Ticker(코어 내장), Wire(코어 내장), LiquidCrystal I2C
 * 핀 연결  : PIR OUT-D4(GPIO2), VCC-VIN(5V) 또는 3V3(모듈 사양 확인), GND-GND
 *            LED (+)-220Ω-D5(GPIO14), (-)-GND
 *            LCD SCL-D1(GPIO5), SDA-D2(GPIO4), VCC-VIN, GND-GND
 *            ※ D4는 부팅 시 HIGH 필요 → 업로드/리셋 순간 PIR 출력이 LOW면 부팅 실패 가능. 그때는 PIR OUT을 뺐다가 리셋 후 꽂기
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (손을 PIR 앞에서 흔들기) / 시리얼 "T 5"
 * 예상 출력:
 *   [모니터]                                [LCD]
 *   PIR + Ticker 준비 (유지 10초)           "PIR Ready" / "LED OFF"
 *   움직임 감지!!! (1회) → LED ON, 10초      "MOTION #1" / "LED ON  10s"
 *   남은 시간 : 9 ... 1                      "LED ON   9s" ...
 *   남은 시간 : 0 → LED OFF                  "MOTION #1" / "LED OFF"
 *   > T 5 → 유지 시간 5초로 변경
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 유지 시간(timeSeconds), LCD 주소
 * 원본 대비: 교재 9-2는 ISR 안에서 Serial 출력·Ticker attach → 여기서는 ISR은 플래그만 세우고 loop에서 처리,
 *            Ticker 콜백도 카운트만 줄이고 LCD/Serial 출력은 loop에서 (I2C를 콜백에서 쓰지 않음)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Ticker.h>              // Ticker 라이브러리 삽입
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== [시험 수정 구간] =====
const int ledPin = D5;           // 외부 LED (GPIO14)
const int motionSensorPin = D4;  // PIR OUT (GPIO2)
int timeSeconds = 10;            // LED 유지 시간(초) — 시리얼 "T n" 으로 변경
#define lcdAddress 0x27          // LCD 주소 (안 나오면 0x3F)
// ===== [수정 구간 끝] =====

LiquidCrystal_I2C lcd(lcdAddress, 16, 2);
Ticker timer2;                   // 1초 카운트다운 Ticker (교재 객체명)
volatile int count = 0;          // 남은 시간(초)
volatile boolean motionFlag = false;  // ISR → loop: 움직임 감지됨
volatile boolean tickFlag = false;    // Ticker → loop: 1초 지남
boolean ledOn = false;           // LED 현재 상태
int detectCount = 0;             // 누적 감지 횟수

// PIR 상승에지 ISR: 플래그만 세움 (Serial/delay/I2C 금지)
void IRAM_ATTR detectsMovement() {
  motionFlag = true;
}

// Ticker 콜백(1초마다): 남은 시간 1 감소 + 플래그
void printCounter() {
  if (count > 0) count--;
  tickFlag = true;
}

// LCD 2행에 LED 상태 + 남은 초 표시
void showStatus() {
  lcd.setCursor(0, 1);
  if (ledOn) {
    char buf[17];
    sprintf(buf, "LED ON  %2ds     ", count);
    lcd.print(buf);
  } else {
    lcd.print("LED OFF         ");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(motionSensorPin, INPUT);         // PIR 입력
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);               // LED 끄기
  lcd.init();
  lcd.backlight();
  lcd.print("PIR Ready");
  showStatus();
  // 상승에지(감지 시작)에서 인터럽트
  attachInterrupt(digitalPinToInterrupt(motionSensorPin), detectsMovement, RISING);
  Serial.println();
  Serial.println("PIR + Ticker 준비 (유지 " + String(timeSeconds) + "초). 시리얼 \"T n\" 으로 유지 시간 변경");
}

void loop() {
  // 1) 움직임 감지 → LED ON, 카운트다운 (재)시작
  if (motionFlag) {
    motionFlag = false;
    detectCount++;
    count = timeSeconds;
    ledOn = true;
    digitalWrite(ledPin, HIGH);
    timer2.detach();
    timer2.attach(1, printCounter);        // 1초 주기 Ticker 시작
    Serial.println("움직임 감지!!! (" + String(detectCount) + "회) → LED ON, " + String(timeSeconds) + "초");
    lcd.setCursor(0, 0);
    lcd.print("MOTION #" + String(detectCount) + "        ");
    showStatus();
  }

  // 2) 1초마다 남은 시간 표시, 0이면 LED OFF
  if (tickFlag) {
    tickFlag = false;
    Serial.println("남은 시간 : " + String(count));
    if (count <= 0) {
      timer2.detach();                     // 타이머 종료
      ledOn = false;
      digitalWrite(ledPin, LOW);
      Serial.println("→ LED OFF");
    }
    showStatus();
  }

  // 3) 시리얼 "T n" → 유지 시간 변경
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd.startsWith("T ")) {
      int t = cmd.substring(2).toInt();
      if (t >= 1 && t <= 99) {
        timeSeconds = t;
        Serial.println("유지 시간 " + String(t) + "초로 변경");
      } else {
        Serial.println("범위 오류 (1~99)");
      }
    } else if (cmd.length() > 0) {
      Serial.println("명령: T n (예: T 5)");
    }
  }
}
