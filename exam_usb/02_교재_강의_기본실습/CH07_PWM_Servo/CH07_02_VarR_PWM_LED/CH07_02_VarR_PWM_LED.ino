/*
 * ==================================================================
 * 코드명   : CH07_02_VarR_PWM_LED
 * 분류     : [수업] 교재 실험 7-2 / 강의 7주 [실습2] 기반 (원문 그대로, 수정 없음)
 * 구현 기능: 0.1초마다 가변저항 ADC 값(0~1023)을 그대로 PWM 듀티비(0~1023)로 출력 → LED 밝기 제어
 * 장/주차  : 7장 아날로그 출력(PWM) / 7주
 * 출처     : 교재 p.200~201 (실험 7-2, 스케치명 ESP8266_SerialMonitor_LEDCtrl), 강의 [7주] p.17~18
 *            original_code/CH07/CH07-02_VarR_PWM_LED_book.txt, CH07-02_VarR_PWM_LED_lec.txt
 * 준비 부품: NodeMCU 1, 10k옴 가변저항 1, LED 1, 220옴 저항 1
 * 라이브러리: 없음
 * 핀 연결  : 가변저항 1-3V, 2(와이퍼)-A0, 3-GND / D5(GPIO14) - 220옴 - LED(+) / LED(-) - GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음 (가변저항을 돌림)
 * 예상 출력: AD값, PWM 파형듀티비 값 = 512
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀
 * 원본 대비: 교재본 기준(delay(100) 있음). 강의본은 전역변수 + delay 없음(시리얼 출력이 쏟아짐) — 그 외 동일.
 *            로직 변경 없음. ADC 10비트 = PWM 10비트라 map() 불필요 (analogWriteRange(1023) 필수)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int varRPin = 0; // 가변저항과 연결된 핀 번호 변수 정의 (A0)
const int ledPin = 14; // D5 LED가 연결된 핀 번호 변수 정의
// ===== [수정 구간 끝] =====

// PWM 범위·시리얼 설정
void setup() {
  analogWriteRange(1023); //또는 analogWriteResolution(10) 10비트 해상도
  Serial.begin(115200); //통신속도 설정
}

// ADC 값 → PWM 출력
void loop() {
  int getVarR = analogRead(varRPin); //아날로그 입력핀에서 AD값 읽음
  analogWrite(ledPin, getVarR); // PWM으로 LED 밝기를 변경
  Serial.println("AD값, PWM 파형듀티비 값 = "+(String)getVarR);
  delay(100); //0.1초
}
