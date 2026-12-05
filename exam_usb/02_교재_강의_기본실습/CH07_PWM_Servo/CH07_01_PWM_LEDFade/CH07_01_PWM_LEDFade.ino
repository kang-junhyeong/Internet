/*
 * ==================================================================
 * 코드명   : CH07_01_PWM_LEDFade
 * 분류     : [수업] 강의 7주 [실습1] / 교재 실험 7-1 기반 (원문 그대로, 수정 없음)
 * 구현 기능: PWM 듀티비 0→1023 증가(밝아짐), 1초 대기, 1023→0 감소(어두워짐), 1초 대기 반복
 * 장/주차  : 7장 아날로그 출력(PWM) / 7주
 * 출처     : 강의 [7주] p.15~16, 교재 p.199~200 (실험 7-1, 스케치명 ESP8266_PWM_LEDCtrl)
 *            original_code/CH07/CH07-01_PWM_LEDFade_lec.txt, CH07-01_PWM_LEDFade_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 220옴 저항 1
 * 라이브러리: 없음
 * 핀 연결  : D5(GPIO14) - 220옴 - LED(+, 긴 다리) / LED(-) - GND  (정논리)
 * 시리얼   : 사용 안 함
 * 입력 예시: 없음
 * 예상 출력: LED 가 약 1초에 걸쳐 밝아지고, 1초 유지, 약 1초에 걸쳐 어두워지고, 1초 꺼짐
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → ledPin
 * 원본 대비: 강의본 기준, 로직 변경 없음. analogWriteRange(1023) 은 원본에 이미 있음
 *            (ESP8266 코어 3.x 기본 범위는 255 → 반드시 필요)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin = 14; // D5 LED가 연결된 핀번호 변수 정의
// ===== [수정 구간 끝] =====

// PWM 범위 설정
void setup() {
  analogWriteRange(1023); //또는 analogWriteResolution(10) 10비트 해상도
}

// LED 밝기 증가 → 감소 반복
void loop() {
  // LED 밝기를 증가
  for(int dutyCycle = 0; dutyCycle < 1024; dutyCycle++){ // 듀티비를 증가
    analogWrite(ledPin, dutyCycle); // PWM으로 LED 밝기를 변경
    delay(1); // 1ms 대기
  }
  delay(1000); // 1000ms 대기

  // LED 밝기를 감소
  for(int dutyCycle = 1023; dutyCycle >= 0; dutyCycle--){ // 듀티비 감소
    analogWrite(ledPin, dutyCycle); // PWM으로 LED 밝기를 변경
    delay(1); // 1ms 대기
  }
  delay(1000); // 1000ms 대기
}
