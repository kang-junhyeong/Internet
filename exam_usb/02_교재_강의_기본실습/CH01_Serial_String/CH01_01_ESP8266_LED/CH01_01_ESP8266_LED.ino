/*
 * ==================================================================
 * 코드명   : CH01_01_ESP8266_LED
 * 분류     : [수업] 강의 1주 p.5 / 교재 그림 1.11 화면 코드 기반 (잘린 끝부분 보완)
 * 구현 기능: 온보드 LED(D4)를 2초 간격으로 켜고 끄며 상태를 시리얼로 출력 (개발환경 설치 확인용)
 * 장/주차  : 1장 개발환경·시리얼 / 1주 (2주 강의 p.21에도 같은 화면 = CH02-01)
 * 출처     : 강의 [1주] p.5, 교재 p.13 그림 1.11, original_code/CH01/CH01-01_ESP8266_LED_lec.txt
 *            (original_code/CH02/CH02-01_ESP8266_LED_lec.txt 와 동일 코드)
 * 준비 부품: NodeMCU 1 (외부 부품 없음)
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED = D4(GPIO2), 부논리(LOW=켜짐, HIGH=꺼짐)
 * 시리얼   : 115200 bps
 * 입력 예시: 없음
 * 예상 출력: 온보드 LED ON, 오프보드 LED OFF  (2초 후) 온보드 LED OFF, 오프보드 LED ON  ... 반복
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 점멸 주기
 * 원본 대비: 화면 밖(15행 이후)이라 보이지 않던 loop()의 닫는 괄호 '}' 추가.
 *            delay(2000)을 BLINK_DELAY 상수로 뺌(값 동일). "오프보드 LED" 문구는 원문 그대로(외부 LED 코드는 원문에 없음).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const unsigned long BLINK_DELAY = 2000;  // 켜짐/꺼짐 유지 시간(ms)
// ===== [수정 구간 끝] =====

// 1회 실행: 핀 모드와 시리얼 속도 설정
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);     // 내장 LED 출력설정
  Serial.begin(115200); // 통신속도 설정
}

// 무한 반복: LED 켬 → 2초 → LED 끔 → 2초
void loop() {

    digitalWrite(LED_BUILTIN, LOW);   // LED 켬 (부논리)
    Serial.println("온보드 LED ON, 오프보드 LED OFF");
    delay(BLINK_DELAY);

    digitalWrite(LED_BUILTIN, HIGH);  // LED 끔
    Serial.println("온보드 LED OFF, 오프보드 LED ON");
    delay(BLINK_DELAY);
}  // [보완] 원문 화면 밖이라 추가한 닫는 괄호
