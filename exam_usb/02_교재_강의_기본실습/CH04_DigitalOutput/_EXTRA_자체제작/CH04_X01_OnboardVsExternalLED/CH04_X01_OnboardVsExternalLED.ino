/*
 * ==================================================================
 * 코드명   : CH04_X01_OnboardVsExternalLED
 * 분류     : [자체] 보충 — 부논리(온보드 D4) vs 정논리(외부 D5) 비교 데모
 * 구현 기능: 같은 HIGH/LOW를 두 LED에 줬을 때 반대로 켜지는 것을 단계별로 보여 주고,
 *            ledOn()/ledOff() 함수로 논리를 감춰 "둘 다 켜기/끄기"를 만드는 방법을 보여 줌 (millis 2초 간격)
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 자체 제작 (강의 4주 p.5~8 부논리/정논리 설명, CH04-01 회로를 근거로 작성)
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = D4(GPIO2) 보드 내장(3.3V-R-LED-핀, 싱크 = 부논리)
 *            외부 LED: D5(GPIO14) - 220Ω - LED(+) / LED(-) - GND (소스 = 정논리)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (자동 진행)
 * 예상 출력: [1단계] 두 핀 모두 HIGH 출력 → 온보드 OFF / 외부 ON
 *            [2단계] 두 핀 모두 LOW 출력  → 온보드 ON / 외부 OFF
 *            [3단계] ledOn() 으로 둘 다 켜기 → 온보드 ON / 외부 ON
 *            [4단계] ledOff() 로 둘 다 끄기 → 온보드 OFF / 외부 OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 부논리 여부, 단계 간격
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int onboardPin = LED_BUILTIN;   // D4(GPIO2) 온보드 LED
const int ledPin = 14;                // D5(GPIO14) 외부 LED
const bool ONBOARD_ACTIVE_LOW = true; // 온보드 = 부논리(LOW=켜짐)
const bool EXTERNAL_ACTIVE_LOW = false; // 외부 = 정논리(HIGH=켜짐). 3.3V-R-LED-핀 으로 배선했다면 true
const unsigned long STEP_INTERVAL = 2000; // 단계 간격(ms)
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0; // 이전 단계 시각
int step = 0;               // 현재 단계(0~3)

// 논리를 고려해 LED 켜기 (부논리면 LOW, 정논리면 HIGH)
void ledOn(int pin, bool activeLow) {
  digitalWrite(pin, activeLow ? LOW : HIGH);
}

// 논리를 고려해 LED 끄기
void ledOff(int pin, bool activeLow) {
  digitalWrite(pin, activeLow ? HIGH : LOW);
}

// 핀 설정, 둘 다 끈 상태로 시작
void setup() {
  pinMode(onboardPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  ledOff(onboardPin, ONBOARD_ACTIVE_LOW);
  ledOff(ledPin, EXTERNAL_ACTIVE_LOW);
  Serial.begin(115200);
  Serial.println();
  Serial.println("부논리(온보드 D4) vs 정논리(외부 D5) 비교 데모 시작");
}

// 2초마다 다음 단계 실행
void loop() {
  if (millis() - lastTime >= STEP_INTERVAL) {
    lastTime = millis();
    switch (step) {
      case 0:
        digitalWrite(onboardPin, HIGH);
        digitalWrite(ledPin, HIGH);
        Serial.println("[1단계] 두 핀 모두 HIGH 출력 → 온보드 OFF / 외부 ON");
        break;
      case 1:
        digitalWrite(onboardPin, LOW);
        digitalWrite(ledPin, LOW);
        Serial.println("[2단계] 두 핀 모두 LOW 출력  → 온보드 ON / 외부 OFF");
        break;
      case 2:
        ledOn(onboardPin, ONBOARD_ACTIVE_LOW);
        ledOn(ledPin, EXTERNAL_ACTIVE_LOW);
        Serial.println("[3단계] ledOn() 으로 둘 다 켜기 → 온보드 ON / 외부 ON");
        break;
      case 3:
        ledOff(onboardPin, ONBOARD_ACTIVE_LOW);
        ledOff(ledPin, EXTERNAL_ACTIVE_LOW);
        Serial.println("[4단계] ledOff() 로 둘 다 끄기 → 온보드 OFF / 외부 OFF");
        Serial.println("------------------------------");
        break;
    }
    step = (step + 1) % 4; // 0→1→2→3→0 반복
  }
}
