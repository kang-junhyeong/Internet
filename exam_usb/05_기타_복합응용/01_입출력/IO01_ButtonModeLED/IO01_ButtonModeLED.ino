/*
 * ==================================================================
 * 코드명   : IO01_ButtonModeLED
 * 분류     : [자체] 복합 응용 (교재 실험 5-2 터치 입력 + 7-1 PWM 페이드 결합)
 * 구현 기능: 터치센서(또는 푸시버튼)를 누를 때마다 LED 모드가 바뀜
 *            0:OFF → 1:ON → 2:BLINK(깜빡임) → 3:FADE(서서히 밝아졌다 어두워짐) → 0:OFF ...
 *            시리얼로 0~3 을 입력해도 해당 모드로 바로 변경. delay() 없이 millis()로 동작
 * 장/주차  : 5장 디지털 입력 + 7장 PWM / 복합
 * 출처     : 자체 제작 (참고: 02_교재_강의_기본실습/CH05_02_Touch_RGB, CH07_01_PWM_LEDFade, CH04_02_MillisBlink)
 * 준비 부품: NodeMCU 1, 터치센서(IM120710023) 1 또는 푸시버튼 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  :
 *   | 부품          | 부품 핀 | NodeMCU        |
 *   |---------------|---------|----------------|
 *   | 터치센서      | SIG     | D4 (GPIO2)     |
 *   |               | VCC/GND | 3V3 / GND      |
 *   | (푸시버튼)    | 한쪽/반대쪽 | D4 / GND (PRESSED LOW 그대로) |
 *   | LED           | +(긴다리) | D5 (GPIO14) -220Ω |
 *   |               | -       | GND            |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (터치) 또는 시리얼에 2
 * 예상 출력: [모드 변경] 1 : ON  →  [모드 변경] 2 : BLINK  →  [모드 변경] 3 : FADE
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, PRESSED(입력 논리), 깜빡임 주기, 페이드 속도
 * 원본 대비: 해당 없음(자체 제작). analogWriteRange(1023) 명시(코어 3.x 기본 255)
 * 검수 수정: PRESSED 기본값 HIGH→LOW (교재 5장 [확정] IM120710023 터치센서는 터치 시 LOW. 기존 HIGH는 터치센서에서 반대로 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int buttonPin = 2;    // D4 터치센서(또는 푸시버튼)
#define PRESSED LOW         // 터치센서(IM120710023, 터치=LOW) / 푸시버튼(핀-GND, 내부 풀업) 모두 LOW. 누르면 HIGH가 되는 입력만 HIGH
const int ledPin = 14;      // D5 외부 LED (PWM 가능)
const unsigned long BLINK_MS = 500;      // BLINK 모드 깜빡임 주기(ms)
const unsigned long FADE_STEP_MS = 10;   // FADE 모드 밝기 1단계 시간(ms)
const int FADE_STEP = 10;                // FADE 모드 밝기 변화량 (0~1023 중)
const unsigned long DEBOUNCE_MS = 50;    // 채터링 무시 시간(ms)
// ===== [수정 구간 끝] =====

String modeName[4] = {"OFF", "ON", "BLINK", "FADE"}; // 모드 이름
int mode = 0;                    // 현재 모드 (0~3)

boolean lastButton = !PRESSED;   // 이전 버튼 상태 (처음엔 안 눌림)
unsigned long lastChangeTime = 0;// 버튼 상태가 마지막으로 바뀐 시간
unsigned long lastTime = 0;      // BLINK/FADE 용 이전 시간
boolean blinkState = false;      // BLINK 모드 LED 상태
int brightness = 0;              // FADE 모드 현재 밝기
int fadeAmount = FADE_STEP;      // FADE 모드 증감 방향(+/-)

// 모드를 바꾸고 변수 초기화, 시리얼 출력
void setMode(int m) {
  mode = m;
  blinkState = false;
  brightness = 0;
  fadeAmount = FADE_STEP;
  lastTime = millis();
  Serial.println("[모드 변경] " + String(mode) + " : " + modeName[mode]);
}

void setup() {
  Serial.begin(115200);          // 통신속도 설정
  if (PRESSED == LOW) pinMode(buttonPin, INPUT_PULLUP); // 푸시버튼: 내부 풀업 (터치센서도 무해)
  else pinMode(buttonPin, INPUT);                       // 누르면 HIGH인 입력
  pinMode(ledPin, OUTPUT);       // LED 출력
  analogWriteRange(1023);        // PWM 범위 0~1023 (코어 3.x 기본은 255)
  analogWrite(ledPin, 0);        // LED 끄기

  Serial.println();
  Serial.println("===== 버튼으로 LED 모드 변경 =====");
  Serial.println("터치(버튼) 누를 때마다 0:OFF → 1:ON → 2:BLINK → 3:FADE");
  Serial.println("시리얼에 0~3 입력해도 모드 변경");
  setMode(0);
}

void loop() {
  // 1) 버튼 상태 변화 검사 (채터링 무시)
  boolean currentButton = digitalRead(buttonPin);   // 현재 버튼 상태
  if (currentButton != lastButton && millis() - lastChangeTime >= DEBOUNCE_MS) {
    lastChangeTime = millis();
    lastButton = currentButton;
    if (currentButton == PRESSED) {   // 누르는 순간(에지)에만 모드 변경
      setMode((mode + 1) % 4);        // 0→1→2→3→0
    }
  }

  // 2) 시리얼 입력 (0~3)
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n'); // 새 줄 문자까지 읽음
    rcvString.trim();                                // \r, 공백 제거
    if (rcvString.length() == 1 && rcvString[0] >= '0' && rcvString[0] <= '3') {
      setMode(rcvString.toInt());
    } else if (rcvString.length() > 0) {
      Serial.println("잘못된 입력: " + rcvString + " (0~3 입력)");
    }
  }

  // 3) 모드별 LED 출력
  switch (mode) {
    case 0:                      // OFF
      analogWrite(ledPin, 0);
      break;
    case 1:                      // ON
      analogWrite(ledPin, 1023);
      break;
    case 2:                      // BLINK
      if (millis() - lastTime >= BLINK_MS) {
        lastTime = millis();
        blinkState = !blinkState;
        analogWrite(ledPin, blinkState ? 1023 : 0);
      }
      break;
    case 3:                      // FADE
      if (millis() - lastTime >= FADE_STEP_MS) {
        lastTime = millis();
        brightness = brightness + fadeAmount;
        if (brightness >= 1023) { brightness = 1023; fadeAmount = -FADE_STEP; } // 최대 → 어두워지기
        if (brightness <= 0)    { brightness = 0;    fadeAmount =  FADE_STEP; } // 최소 → 밝아지기
        analogWrite(ledPin, brightness);
      }
      break;
  }
}
