/*
 * ==================================================================
 * 코드명   : CH04_01_DelayBlink
 * 분류     : [수업] 강의 4주 [실습 1] / 교재 실험 4-1 기반
 * 구현 기능: delay()로 온보드 LED(D4, 부논리)와 외부 LED(D5, 정논리)를 2초마다 함께 깜박임
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 강의 [4주] 디지털출력 p.9~12, 교재 p.115~116 (실험 4-1, ESP8266_Delay_LED_On)
 *            original_code/CH04/CH04-01_DelayBlink_lec.txt, CH04-01_DelayBlink_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 저항 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = D4(GPIO2, 보드 내장, LOW=켜짐)
 *            외부 LED: D5(GPIO14) - 220Ω - LED(+ 긴다리) / LED(- 짧은다리) - GND
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: 온보드 LED ON, 오프보드 LED ON   (2초 후)  온보드 LED OFF, 오프보드 LED OFF  반복
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED 핀, 깜박임 간격
 * 원본 대비: 강의판 그대로(교재판은 주석·문자열 띄어쓰기 "온보드LED"만 다름 → 하나로 통합).
 *            delay(2000)의 2000을 BLINK_DELAY 상수로 뺌(값 동일).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin=14; //D5 LED에 연결된 핀 번호 정의
const unsigned long BLINK_DELAY = 2000; // 깜박임 간격(ms), 원본 delay(2000)
// ===== [수정 구간 끝] =====

// 핀 모드와 시리얼 초기화
void setup() {
  pinMode(LED_BUILTIN, OUTPUT); // 온보드 LED 출력설정
  pinMode(ledPin, OUTPUT); // 오프보드 LED 핀 출력설정
  Serial.begin(115200); // 통신속도 설정
}

// 켜기 → 2초 → 끄기 → 2초 반복 (delay = 차단 함수)
void loop() {

      digitalWrite(LED_BUILTIN, LOW);   // 온보드 LED 켬 (부논리: LOW=켜짐)
      digitalWrite(ledPin, HIGH);   // 오프보드 LED 켬 (정논리: HIGH=켜짐)
      Serial.println("온보드 LED ON, 오프보드 LED ON");
      delay(BLINK_DELAY);

      digitalWrite(LED_BUILTIN, HIGH);  // 온 보드 LED 끔
      digitalWrite(ledPin, LOW);  // 오프보드 LED 끔
      Serial.println("온보드 LED OFF, 오프보드 LED OFF");
      delay(BLINK_DELAY);
}
