/*
 * ==================================================================
 * 코드명   : CH04_02_MillisBlink
 * 분류     : [수업] 강의 4주 [실습 2] / 교재 실험 4-2 기반
 * 구현 기능: millis()로 온보드 LED(D4)와 외부 LED(D5)를 2초마다 깜박임 (비차단 방식)
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 강의 [4주] 디지털출력 p.13~14, 교재 p.117~118 (실험 4-2, ESP8266_millis_LED_On)
 *            original_code/CH04/CH04-02_MillisBlink_lec.txt, CH04-02_MillisBlink_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 저항 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = D4(GPIO2, LOW=켜짐) / 외부 LED: D5(GPIO14) - 220Ω - LED - GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: 2초마다 "온보드 LED ON, 오프보드 LED ON" / "온보드 LED OFF, 오프보드 LED OFF" 번갈아
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED 핀, timeInterval
 * 원본 대비: 강의판 그대로(교재판은 공백·주석만 다름). 로직 변경 없음.
 *            (교재 실험 4-2 제목이 "delay()"로 오인쇄되어 있으나 내용은 millis())
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin=14; //D5 LED에 연결된 핀 번호 정의
const long timeInterval = 2000; // 깜박이는 시간 간격 (milliseconds)
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0; // millis() 함수가 리턴한 이전 시간을 저장하는 변수
boolean ledState = HIGH; // 온보드 LED 끔

// 핀 모드, 초기 LED 상태, 시리얼 초기화
void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정
  digitalWrite(LED_BUILTIN, ledState); // 초기상태로 온보드 LED 끔
  digitalWrite(ledPin, !ledState); // 초기상태로 오프보드 LED 끔
  Serial.begin(115200); // 통신속도 설정
}

// 2초가 지날 때마다 LED 상태를 반전 (loop가 멈추지 않음)
void loop() {

  if (millis() - lastTime > timeInterval) { // 2초가 지났는지 확인
    lastTime = millis(); // 현재시간을 이전시간에 저장

    ledState=!ledState;
    digitalWrite(LED_BUILTIN, ledState); // 온보드 LED 출력
    digitalWrite(ledPin, !ledState); // 오프보드 LED 출력

    if (ledState == LOW) {
      Serial.println("온보드 LED ON, 오프보드 LED ON");
    } else {
      Serial.println("온보드 LED OFF, 오프보드 LED OFF");
    }
  }
}
