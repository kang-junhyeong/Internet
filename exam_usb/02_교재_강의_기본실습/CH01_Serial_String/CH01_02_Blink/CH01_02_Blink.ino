/*
 * ==================================================================
 * 코드명   : CH01_02_Blink
 * 분류     : [수업] 교재 실험 1-1 기반 (아두이노 기본 예제 01.Basics/Blink)
 * 구현 기능: 온보드 LED(LED_BUILTIN=D4)를 1초 간격으로 ON/OFF 반복 → 개발환경 구축 확인
 * 장/주차  : 1장 개발환경 / 1주
 * 출처     : 교재 p.14~17 (실험 1-1, 그림 1.13·1.16), original_code/CH01/CH01-02_Blink_book.txt
 * 준비 부품: NodeMCU 1 (외부 부품 없음)
 * 라이브러리: 없음
 * 핀 연결  : LED_BUILTIN = D4(GPIO2), 부논리(LOW=켜짐)
 * 시리얼   : 사용 안 함
 * 입력 예시: 없음
 * 예상 출력: 파란 온보드 LED가 1초 켜짐 / 1초 꺼짐 반복 (시리얼 출력 없음)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 점멸 주기
 * 원본 대비: 화면 밖이던 1~15행(예제 헤더 주석)을 짧은 주석으로 대체.
 *            delay(1000)을 BLINK_DELAY 상수로 뺌(값 동일).
 *            원문 주석 "HIGH = on"은 AVR 기준 → ESP8266 온보드 LED는 부논리라 HIGH=꺼짐 (주석만 정정, 동작 동일).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
/*
  Blink  (원 예제 헤더 1~15행은 교재 화면 밖)
  ...
  by Arturo Guadalupi
  modified 8 Sep 2016
  by Colby Newman

  This example code is in the public domain.

  https://www.arduino.cc/en/Tutorial/BuiltInExamples/Blink
*/

// ===== [시험 수정 구간] =====
const unsigned long BLINK_DELAY = 1000;  // 점멸 간격(ms)
// ===== [수정 구간 끝] =====

// the setup function runs once when you press reset or power the board
void setup() {
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(LED_BUILTIN, OUTPUT);
}

// the loop function runs over and over again forever
void loop() {
  digitalWrite(LED_BUILTIN, HIGH);  // (원문: turn the LED on) ESP8266 온보드 LED는 부논리 → 실제로는 꺼짐
  delay(BLINK_DELAY);               // wait for a second
  digitalWrite(LED_BUILTIN, LOW);   // (원문: turn the LED off) ESP8266 온보드 LED는 부논리 → 실제로는 켜짐
  delay(BLINK_DELAY);               // wait for a second
}
