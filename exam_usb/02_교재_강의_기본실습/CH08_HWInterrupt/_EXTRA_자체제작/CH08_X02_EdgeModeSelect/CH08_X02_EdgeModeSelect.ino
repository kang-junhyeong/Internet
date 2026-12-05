/*
 * ==================================================================
 * 코드명   : CH08_X02_EdgeModeSelect
 * 분류     : [자체] 보충 — RISING / FALLING / CHANGE 모드 차이를 시리얼로 바꿔 가며 비교
 * 구현 기능: 시리얼 명령으로 인터럽트 모드 변경(detachInterrupt → attachInterrupt),
 *            ISR이 볼 때마다 핀 값과 횟수를 기록 → loop에서 출력. "0" 명령은 횟수 초기화
 * 장/주차  : 8장 하드웨어 인터럽트 / 9주
 * 출처     : 자체 작성 (참고: 강의 p.10 mode 표 LOW/CHANGE/RISING/FALLING)
 * 준비 부품: NodeMCU 1, 터치스위치 또는 PIR 또는 푸시버튼 1
 * 라이브러리: 없음
 * 핀 연결  : 입력-D4(GPIO2) (터치 S/PIR 출력, 또는 버튼-GND / 내부 풀업 사용), 모듈 V-3V, G-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: R (RISING)  /  F (FALLING)  /  C (CHANGE)  /  0 (횟수 초기화)  /  ?
 * 예상 출력: 모드 변경 → FALLING
 *            [FALLING] 인터럽트 #3  핀 값=0(LOW)
 *            ※터치 1회: RISING·FALLING은 1번씩, CHANGE는 2번(누를 때+뗄 때) 증가해야 정상
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 입력 핀
 * 원본 대비: 해당 없음(자체 작성). 모드 LOW는 ESP8266에서 레벨 인터럽트(ONLOW)라 계속 발생하므로 제외
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int inputPin = 2;   // D4(GPIO2) 입력
// ===== [수정 구간 끝] =====

volatile unsigned long intCount = 0;   // 인터럽트 총 횟수
volatile int lastPinValue = 0;         // ISR 시점의 핀 값
volatile boolean intFlag = false;      // 새 인터럽트 발생 플래그

int currentMode = FALLING;             // 현재 모드
unsigned long printedCount = 0;        // 마지막으로 출력한 횟수

// ISR: 횟수 증가 + 핀 값 기록
void IRAM_ATTR edgeISR() {
  intCount++;
  lastPinValue = digitalRead(inputPin);
  intFlag = true;
}

// 모드 이름 문자열 반환
String modeName(int m) {
  if (m == RISING)  return "RISING";
  if (m == FALLING) return "FALLING";
  if (m == CHANGE)  return "CHANGE";
  return "?";
}

// 인터럽트 모드 변경
void setMode(int m) {
  detachInterrupt(digitalPinToInterrupt(inputPin));          // 기존 해제
  currentMode = m;
  attachInterrupt(digitalPinToInterrupt(inputPin), edgeISR, currentMode); // 새 모드 등록
  Serial.println("모드 변경 → " + modeName(currentMode));
}

void setup() {
  Serial.begin(115200);
  pinMode(inputPin, INPUT_PULLUP);
  setMode(FALLING);
  Serial.println("명령: R=RISING, F=FALLING, C=CHANGE, 0=횟수초기화, ?=상태");
}

void loop() {
  // 1) 시리얼 명령 처리
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "R" || cmd == "RISING") setMode(RISING);
    else if (cmd == "F" || cmd == "FALLING") setMode(FALLING);
    else if (cmd == "C" || cmd == "CHANGE") setMode(CHANGE);
    else if (cmd == "0") {
      noInterrupts();          // 임계 구역: ISR과 공유하는 변수 수정
      intCount = 0;
      interrupts();
      printedCount = 0;
      Serial.println("횟수 초기화");
    }
    else if (cmd == "?") {
      Serial.println("현재 모드: " + modeName(currentMode) + ", 핀 값: " + String(digitalRead(inputPin)));
    }
    else if (cmd.length() > 0) Serial.println("알 수 없는 명령: " + cmd);
  }

  // 2) 새 인터럽트가 있으면 출력
  if (intFlag) {
    noInterrupts();            // 임계 구역: 여러 변수를 한 번에 일관되게 복사
    unsigned long cnt = intCount;
    int pinVal = lastPinValue;
    intFlag = false;
    interrupts();

    if (cnt != printedCount) {
      Serial.print("[" + modeName(currentMode) + "] 인터럽트 #");
      Serial.print(cnt);
      Serial.print("  핀 값=");
      Serial.println(pinVal ? "1(HIGH)" : "0(LOW)");
      printedCount = cnt;
    }
  }
}
