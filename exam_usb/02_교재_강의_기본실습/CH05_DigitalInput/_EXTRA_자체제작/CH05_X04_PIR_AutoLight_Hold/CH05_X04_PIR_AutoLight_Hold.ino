/*
 * ==================================================================
 * 코드명   : CH05_X04_PIR_AutoLight_Hold
 * 분류     : [자체] 보충 — PIR 자동 조명 (마지막 감지 후 일정 시간 유지, millis)
 * 구현 기능: PIR이 HIGH(움직임)이면 LED 켜고, 움직임이 끝난 뒤에도 HOLD_TIME 동안 켜 둠.
 *            유지 중 다시 감지되면 시간이 처음부터 다시 시작(재트리거). 시리얼 'S'로 남은 시간 확인
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 자체 제작 (CH05-05 PIR+LED 회로 + CH04-02 millis 패턴)
 * 준비 부품: NodeMCU 1, PIR SEN0171(또는 HC-SR501) 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  : PIR 출력 - D4(GPIO2), Vcc - 3V3(HC-SR501은 5V=VIN), GND - GND
 *            LED: D5(GPIO14) - 220Ω - LED - GND
 * 시리얼   : 115200 bps
 * 입력 예시: S  (상태 확인)
 * 예상 출력: 움직임 감지 → 조명 ON
 *            움직임 계속 → 유지 시간 연장
 *            5초 동안 움직임 없음 → 조명 OFF
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 유지 시간
 * 원본 대비: 해당 없음(자체 제작). 원문(CH05-05)은 PIR이 HIGH인 동안(약 2.3~3초)만 켬.
 *            HC-SR501이면 전원 후 30~60초 워밍업 동안 오동작 가능(일반 지식).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int motionSensorPin = 2;           // D4 PIR 출력
const int ledPin = 14;                   // D5 조명 LED
const unsigned long HOLD_TIME = 5000;    // 마지막 감지 후 유지 시간(ms)
// ===== [수정 구간 끝] =====

boolean lastPirStatus = LOW;    // 이전 PIR 상태
boolean currentPirStatus = LOW; // 현재 PIR 상태
bool lightOn = false;           // 조명 상태
unsigned long lastMotionTime = 0; // 마지막으로 움직임이 있던 시각

// 핀 설정
void setup() {
  pinMode(motionSensorPin, INPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.begin(115200);
  Serial.println();
  Serial.print("PIR 자동 조명 시작, 유지 시간(ms) = ");
  Serial.println(HOLD_TIME);
}

// PIR 읽기 → 조명 켜기/유지/끄기
void loop() {
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'S' || ch == 's') {
      Serial.print("조명 ");
      Serial.print(lightOn ? "ON" : "OFF");
      if (lightOn && currentPirStatus == LOW) {
        unsigned long passed = millis() - lastMotionTime;
        Serial.print(", 남은 시간(ms) = ");
        Serial.print(passed < HOLD_TIME ? HOLD_TIME - passed : 0);
      }
      Serial.println();
    }
  }

  currentPirStatus = digitalRead(motionSensorPin);

  if (currentPirStatus == HIGH) {          // 움직임이 있는 동안 계속 시각 갱신
    lastMotionTime = millis();
    if (!lightOn) {
      lightOn = true;
      digitalWrite(ledPin, HIGH);
      Serial.println("움직임 감지 → 조명 ON");
    } else if (lastPirStatus == LOW) {     // 유지 중 다시 감지(상승 에지)
      Serial.println("움직임 다시 감지 → 유지 시간 연장");
    }
  }

  if (lastPirStatus == HIGH && currentPirStatus == LOW) { // PIR 출력 끝(하강 에지)
    Serial.println("PIR 출력 종료 → 유지 시간 카운트 시작");
  }

  if (lightOn && currentPirStatus == LOW && millis() - lastMotionTime >= HOLD_TIME) {
    lightOn = false;
    digitalWrite(ledPin, LOW);
    Serial.print(HOLD_TIME / 1000);
    Serial.println("초 동안 움직임 없음 → 조명 OFF");
    Serial.println("======================");
  }

  lastPirStatus = currentPirStatus;
}
