/*
 * ==================================================================
 * 코드명   : CH08_00_ISRForm
 * 분류     : [수업] 강의 p.10~11 / 교재 p.216~217 함수 원형·ISR 형태 기반 (문법 조각 → 실행 데모로 보완)
 * 구현 기능: attachInterrupt / detachInterrupt / interrupts / noInterrupts 사용법을 한 스케치로 확인
 *            - D4 입력이 FALLING(HIGH→LOW)할 때마다 ISR에서 횟수 증가
 *            - 시리얼 "A" = attachInterrupt(인터럽트 등록), "D" = detachInterrupt(해제)
 *            - loop는 noInterrupts()~interrupts() 사이에서 횟수를 안전하게 복사해 출력
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 강의 [9주] p.10~11, 교재 p.216~217, original_code/CH08/CH08-00_ISRForm_lec.txt, _book.txt
 * 준비 부품: NodeMCU 1, 터치스위치(IM120710023) 또는 푸시버튼 1
 * 라이브러리: 없음
 * 핀 연결  : 터치스위치 S-D4(GPIO2), V-3V, G-GND  (버튼이면 D4-버튼-GND, 내부 풀업 사용)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: A  /  D
 * 예상 출력: [등록] attachInterrupt(D4, touchISR, 모드) → (1초마다) [등록중] 인터럽트 횟수 : 3
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 입력 핀, 모드
 * 원본 대비: 원문은 함수 원형 표와 ISR 뼈대뿐(실행 불가). 원형의 attachinterrupt(소문자 i)는
 *            실제 함수명 attachInterrupt로 표기. ISR 형태는 교재식 "void IRAM_ATTR ISR이름()" 사용
 *            (강의식 "ICACHE_RAM_ATTR void ..."도 컴파일되지만 코어 3.x에서 deprecated 경고)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int inputPin = 2;          // D4(GPIO2) 터치스위치/버튼 입력 (D0=GPIO16은 인터럽트 불가!)
#define INT_MODE FALLING         // RISING / FALLING / CHANGE 중 선택
// ===== [수정 구간 끝] =====

volatile unsigned long intCount = 0;   // ISR에서 바뀌는 변수 → 반드시 volatile
boolean attached = false;              // 현재 인터럽트 등록 여부

// 인터럽트 서비스 루틴(ISR): 매개변수·반환값 없음, 짧게, delay/Serial 금지
void IRAM_ATTR touchISR() {
  intCount++;   // 횟수만 증가
}

// 인터럽트 등록 함수
void attachMyInterrupt() {
  attachInterrupt(digitalPinToInterrupt(inputPin), touchISR, INT_MODE); // 핀, ISR, 모드
  attached = true;
  Serial.println("[등록] attachInterrupt(D4, touchISR, 모드)");
}

// 인터럽트 해제 함수
void detachMyInterrupt() {
  detachInterrupt(digitalPinToInterrupt(inputPin)); // 지정 핀 인터럽트 해제
  attached = false;
  Serial.println("[해제] detachInterrupt(D4) → 입력이 바뀌어도 횟수 증가 안 함");
}

void setup() {
  Serial.begin(115200);              // 통신속도 설정
  pinMode(inputPin, INPUT_PULLUP);   // 입력 설정 (버튼용 내부 풀업, 터치모듈이면 영향 없음)
  attachMyInterrupt();               // 시작 시 인터럽트 등록
  Serial.println("명령: A=등록, D=해제");
}

void loop() {
  // 1) 시리얼 명령 처리
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();                      // \r 제거
    cmd.toUpperCase();
    if (cmd == "A") attachMyInterrupt();
    else if (cmd == "D") detachMyInterrupt();
    else if (cmd.length() > 0) Serial.println("알 수 없는 명령: " + cmd);
  }

  // 2) 1초마다 횟수 출력 (임계 구역에서 안전하게 복사)
  static unsigned long lastTime = 0;
  if (millis() - lastTime >= 1000) {
    lastTime = millis();
    noInterrupts();                  // 전체 인터럽트 비활성화 (아주 짧게만!)
    unsigned long copyCount = intCount;
    interrupts();                    // 전체 인터럽트 다시 활성화
    Serial.print(attached ? "[등록중] " : "[해제중] ");
    Serial.print("인터럽트 횟수 : ");
    Serial.println(copyCount);
  }
}
