/*
 * ==================================================================
 * 코드명   : IO03_PIRAutoLight
 * 분류     : [자체] 복합 응용 (교재 실험 5-5 PIR→LED 확장)
 * 구현 기능: PIR이 움직임을 감지하면 LED(조명) ON, 마지막 감지 후 LIGHT_TIMEOUT 초 동안
 *            움직임이 없으면 자동 OFF. 켜져 있는 동안 다시 감지되면 타이머 연장.
 *            감지/연장/소등을 시간과 함께 시리얼에 보고, 1초마다 남은 시간 출력
 *            시리얼: S = 상태, T숫자 = 타임아웃 초 변경 (예: T20)
 * 장/주차  : 5장 디지털 입력(PIR) / 복합
 * 출처     : 자체 제작 (참고: CH05_05_PIR_LED, CH09_02_PIRTicker10s 의 10초 유지 아이디어)
 * 준비 부품: NodeMCU 1, PIR(SEN0171) 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  :
 *   | 부품 | 부품 핀 | NodeMCU           |
 *   |------|---------|-------------------|
 *   | PIR  | OUT     | D4 (GPIO2)        |
 *   |      | VCC/GND | 3V3(또는 VIN) / GND |
 *   | LED  | +       | D5 (GPIO14) -220Ω |
 *   |      | -       | GND               |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: T5   /   S
 * 예상 출력: [  12.3 s] 움직임 감지 → 조명 ON (3번째)
 *            남은 시간: 9 s ... 1 s
 *            [  22.3 s] 10 s 동안 움직임 없음 → 조명 OFF (켜진 시간 10.0 s)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, LIGHT_TIMEOUT(초)
 * 원본 대비: 해당 없음(자체 제작). PIR 센서 자체 유지시간이 있으므로 실제 소등은 그보다 늦을 수 있음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int motionSensorPin = 2;   // D4 PIR 출력
const int ledPin = 14;           // D5 LED(조명)
unsigned long LIGHT_TIMEOUT = 10; // 마지막 감지 후 유지 시간(초)
// ===== [수정 구간 끝] =====

boolean lightOn = false;          // 조명 상태
boolean lastPIR = LOW;            // 이전 PIR 상태
unsigned long lastMotionTime = 0; // 마지막 감지 시간(ms)
unsigned long lightOnTime = 0;    // 조명 켠 시간(ms)
unsigned long lastReport = 0;     // 남은시간 출력용
int detectCount = 0;              // 감지(점등) 횟수

// 현재 시각을 "[  12.3 s]" 형식으로
String timeStamp() {
  String s = String(millis() / 1000.0, 1);
  while (s.length() < 6) s = " " + s;
  return "[" + s + " s] ";
}

void setup() {
  Serial.begin(115200);
  pinMode(motionSensorPin, INPUT);   // PIR 입력
  pinMode(ledPin, OUTPUT);           // LED 출력
  digitalWrite(ledPin, LOW);
  Serial.println();
  Serial.println("===== PIR 자동 조명 (타임아웃 " + String(LIGHT_TIMEOUT) + " s) =====");
  Serial.println("S: 상태, T숫자: 타임아웃 변경(예: T20)");
}

void loop() {
  boolean currentPIR = digitalRead(motionSensorPin);  // PIR 상태 읽기

  // 1) 움직임 감지 (상승 에지에서 보고)
  if (currentPIR == HIGH) {
    lastMotionTime = millis();           // 감지 중이면 계속 갱신 (타이머 연장)
    if (lastPIR == LOW) {                // 막 감지됨
      if (!lightOn) {
        lightOn = true;
        lightOnTime = millis();
        lastReport = millis();
        detectCount++;
        digitalWrite(ledPin, HIGH);
        Serial.println(timeStamp() + "움직임 감지 → 조명 ON (" + String(detectCount) + "번째)");
      } else {
        Serial.println(timeStamp() + "재감지 → 타이머 연장");
      }
    }
  }
  lastPIR = currentPIR;

  // 2) 타임아웃 검사
  if (lightOn) {
    unsigned long elapsed = millis() - lastMotionTime;
    if (elapsed >= LIGHT_TIMEOUT * 1000) {
      lightOn = false;
      digitalWrite(ledPin, LOW);
      Serial.println(timeStamp() + String(LIGHT_TIMEOUT) + " s 동안 움직임 없음 → 조명 OFF (켜진 시간 "
                     + String((millis() - lightOnTime) / 1000.0, 1) + " s)");
    } else if (millis() - lastReport >= 1000) {   // 1초마다 남은 시간
      lastReport = millis();
      unsigned long remain = (LIGHT_TIMEOUT * 1000 - elapsed + 999) / 1000; // 올림
      Serial.println("  남은 시간: " + String(remain) + " s");
    }
  }

  // 3) 시리얼 명령
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString == "S") {
      Serial.println("[상태] 조명 " + String(lightOn ? "ON" : "OFF") + ", PIR=" + String(currentPIR)
                     + ", 타임아웃 " + String(LIGHT_TIMEOUT) + " s, 점등 " + String(detectCount) + "회");
    } else if (rcvString.startsWith("T") && rcvString.substring(1).toInt() > 0) {
      LIGHT_TIMEOUT = rcvString.substring(1).toInt();
      Serial.println("타임아웃 변경 → " + String(LIGHT_TIMEOUT) + " s");
    } else if (rcvString.length() > 0) {
      Serial.println("알 수 없는 명령: " + rcvString);
    }
  }
}
