/*
 * ==================================================================
 * 코드명   : IO05_PotPWMLED
 * 분류     : [자체] 복합 응용 (교재 실험 7-2 가변저항→PWM LED 정리판)
 * 구현 기능: 가변저항(A0) 값을 읽어 LED(D5) 밝기를 PWM으로 조절
 *            값이 바뀔 때만 시리얼에 ADC / PWM / 밝기(%) / 막대그래프 출력
 *            시리얼 I = 반전 모드 토글(돌리면 반대로 어두워짐)
 * 장/주차  : 6장 아날로그 입력 + 7장 PWM / 복합
 * 출처     : 자체 제작 (참고: CH07_02_VarR_PWM_LED, CH06_02_VarR)
 * 준비 부품: NodeMCU 1, 가변저항(10kΩ) 1, LED 1, 220Ω 1
 * 라이브러리: 없음
 * 핀 연결  :
 *   | 부품      | 부품 핀    | NodeMCU           |
 *   |-----------|------------|-------------------|
 *   | 가변저항  | 양 끝      | 3V3 / GND         |
 *   |           | 가운데     | A0                |
 *   | LED       | + / -      | D5 (GPIO14) -220Ω / GND |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (가변저항 돌림)   /   I
 * 예상 출력: ADC  512 → PWM  512 ( 50%) ##########
 *            반전 모드 → ON
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, CHANGE_MIN(출력 민감도), 주기
 * 원본 대비: 해당 없음(자체 제작). analogWriteRange(1023) 명시
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int varRPin = 0;        // A0 가변저항
const int ledPin = 14;        // D5 LED
const int CHANGE_MIN = 8;     // 이만큼 이상 변해야 시리얼 출력 (ADC 잡음 무시)
const unsigned long INTERVAL = 50; // 읽기 주기(ms)
boolean invertMode = false;   // true 면 반대로 (돌릴수록 어두워짐)
// ===== [수정 구간 끝] =====

int lastPrinted = -100;       // 마지막으로 출력한 ADC 값
unsigned long lastTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  analogWriteRange(1023);     // PWM 0~1023
  Serial.println();
  Serial.println("===== 가변저항 → LED 밝기 (I: 반전) =====");
}

void loop() {
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString == "I") {
      invertMode = !invertMode;
      Serial.println("반전 모드 → " + String(invertMode ? "ON" : "OFF"));
      lastPrinted = -100;     // 바로 다시 출력
    }
  }

  if (millis() - lastTime >= INTERVAL) {
    lastTime = millis();
    int adcRValue = analogRead(varRPin);          // 0~1023
    adcRValue = constrain(adcRValue, 0, 1023);
    int pwmValue = invertMode ? 1023 - adcRValue : adcRValue;
    analogWrite(ledPin, pwmValue);                // 밝기 출력

    if (abs(adcRValue - lastPrinted) >= CHANGE_MIN) {
      lastPrinted = adcRValue;
      int percent = map(pwmValue, 0, 1023, 0, 100);
      String bar = "";
      for (int i = 0; i < percent / 5; i++) bar += "#";   // 5%당 # 하나
      char buf[48];
      sprintf(buf, "ADC %4d → PWM %4d (%3d%%) ", adcRValue, pwmValue, percent);
      Serial.println(String(buf) + bar);
    }
  }
}
