/*
 * ==================================================================
 * 코드명   : CH08_X03_InterruptCounter
 * 분류     : [자체] 보충 — volatile 카운터 + noInterrupts()/interrupts() 임계 구역 읽기 연습
 * 구현 기능: 입력 핀의 FALLING 인터럽트 횟수를 ISR에서 셈.
 *            loop는 1초마다 임계 구역 안에서 "총 횟수"와 "최근 1초 횟수"를 복사·초기화하여 출력
 *            (PIR 감지 횟수, 터치 횟수, 회전 펄스 수(rpm) 세기 등에 응용)
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 자체 작성 (참고: 교재 p.217 interrupts()/noInterrupts() 표, 실험 8-4 volatile 카운터)
 * 준비 부품: NodeMCU 1, 터치스위치/버튼/PIR 중 1
 * 라이브러리: 없음
 * 핀 연결  : 입력-D4(GPIO2) (버튼이면 D4-버튼-GND, 내부 풀업), 모듈 V-3V, G-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: RESET  (총 횟수 0으로)
 * 예상 출력: 경과 5초 | 최근 1초: 2회 | 총: 7회
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 모드, 출력 주기
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int inputPin = 2;                    // D4(GPIO2)
#define COUNT_MODE FALLING                 // 세는 에지
const unsigned long PRINT_INTERVAL = 1000; // 출력 주기(ms)
// ===== [수정 구간 끝] =====

volatile unsigned long totalCount = 0;     // 총 횟수 (ISR에서 증가 → volatile)
volatile unsigned long periodCount = 0;    // 이번 주기 횟수

unsigned long lastTime = 0;                // 마지막 출력 시각

// ISR: 두 카운터 증가만
void IRAM_ATTR countISR() {
  totalCount++;
  periodCount++;
}

void setup() {
  Serial.begin(115200);
  pinMode(inputPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(inputPin), countISR, COUNT_MODE);
  Serial.println("인터럽트 횟수 세기 시작 (RESET 입력 시 초기화)");
}

void loop() {
  // 시리얼 명령: RESET
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "RESET") {
      noInterrupts();          // 임계 구역 시작
      totalCount = 0;
      periodCount = 0;
      interrupts();            // 임계 구역 끝
      Serial.println("카운터 초기화");
    }
  }

  // 주기마다 출력
  if (millis() - lastTime >= PRINT_INTERVAL) {
    lastTime = millis();

    // ★ 32비트 변수라도 "읽기 + 0으로 초기화"는 두 동작이라 그 사이에 ISR이 끼어들 수 있음
    //   → noInterrupts()로 막고 복사한 뒤 바로 interrupts() (임계 구역은 최대한 짧게)
    noInterrupts();
    unsigned long total  = totalCount;
    unsigned long period = periodCount;
    periodCount = 0;
    interrupts();

    Serial.print("경과 ");
    Serial.print(millis() / 1000);
    Serial.print("초 | 최근 ");
    Serial.print(PRINT_INTERVAL / 1000.0, 1);
    Serial.print("초: ");
    Serial.print(period);
    Serial.print("회 | 총: ");
    Serial.print(total);
    Serial.println("회");
  }
}
