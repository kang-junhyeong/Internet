/*
 * ==================================================================
 * 코드명   : CH07_X01_Serial_LED_PWM
 * 분류     : [자체] 보충 — CH07-05(MQTT 슬라이더 LED 밝기)의 MQTT 없는 시리얼 버전
 * 구현 기능: 시리얼로 0~1023 숫자를 받아 LED PWM 듀티비로 출력 (범위 밖 값은 제한, 숫자 아님은 무시)
 *            추가 명령: ON(1023) / OFF(0) / 50%(퍼센트 입력)
 * 장/주차  : 7장 아날로그 출력(PWM) / 7주
 * 출처     : 자체 제작 (CH07_05_MQTT_PWM_LED 의 callback 로직: 문자열 → toInt() → analogWrite)
 * 준비 부품: NodeMCU 1, LED 1, 220옴 저항 1
 * 라이브러리: 없음
 * 핀 연결  : D5(GPIO14) - 220옴 - LED(+) / LED(-) - GND  (정논리)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 512   /   1023   /   0   /   ON   /   OFF   /   25%
 * 예상 출력: value : 512 (듀티비 50.0 %)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → ledPin, PWM_MAX
 * 원본 대비: 해당 없음 (자체 제작)
 *            analogWriteRange(1023) 필수 — ESP8266 코어 3.x 기본값은 255
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin = D5;      // LED 핀 (GPIO14)
const int PWM_MAX = 1023;   // PWM 최댓값 (analogWriteRange 와 같게)
// ===== [수정 구간 끝] =====

// PWM 범위·핀 초기화
void setup() {
  pinMode(ledPin, OUTPUT);
  analogWriteRange(PWM_MAX); // 0~1023 범위 (코어 3.x 기본 255 이므로 반드시 설정)
  analogWrite(ledPin, 0);    // LED 끄기
  Serial.begin(115200);
  Serial.println();
  Serial.println("0~1023 숫자, ON, OFF, 50% 형식 입력");
}

// 시리얼 한 줄 수신 → PWM 출력
void loop() {
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim(); // \r, 공백 제거
    if (rcvString.length() == 0) return;

    int value = -1;
    String up = rcvString;
    up.toUpperCase();

    // ===== [시험 수정 구간: 명령 처리] =====
    if (up == "ON") value = PWM_MAX;
    else if (up == "OFF") value = 0;
    else if (rcvString.endsWith("%")) {                       // 퍼센트 입력
      String num = rcvString.substring(0, rcvString.length() - 1);
      if (isNumber(num)) value = map(constrain(num.toInt(), 0, 100), 0, 100, 0, PWM_MAX);
    }
    else if (isNumber(rcvString)) value = constrain(rcvString.toInt(), 0, PWM_MAX);
    // ===== [수정 구간 끝] =====

    if (value < 0) {
      Serial.println("잘못된 입력: " + rcvString);
      return;
    }
    analogWrite(ledPin, value); // PWM 값 출력
    Serial.println("value : " + String(value) + " (듀티비 " + String(value * 100.0 / PWM_MAX, 1) + " %)");
  }
}

// 문자열이 0~9 숫자로만 이루어졌는지 확인
bool isNumber(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  return true;
}
