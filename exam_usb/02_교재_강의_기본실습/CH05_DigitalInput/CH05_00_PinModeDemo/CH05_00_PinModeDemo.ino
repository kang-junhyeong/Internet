/*
 * ==================================================================
 * 코드명   : CH05_00_PinModeDemo
 * 분류     : [수업] 교재 5장 pinMode 코드 조각(p.144~146) 기반 실행용 데모
 * 구현 기능: D4(GPIO2)를 입력(INPUT 또는 INPUT_PULLUP)으로 설정하고, 값이 바뀔 때마다 시리얼에 출력
 *            → 자석스위치(외부/내부 풀업)·터치센서 배선 확인용
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 교재 p.144(외부 풀업 pinMode(2, INPUT)), p.145(내부 풀업 pinMode(2, INPUT_PULLUP)),
 *            p.146(터치센서 pinMode(2, INPUT)) / original_code/CH05/CH05-00_PinModeSnippets_book.txt
 * 준비 부품: NodeMCU 1, 자석스위치 또는 터치센서(IM120710023) 또는 푸시버튼 1
 * 라이브러리: 없음
 * 핀 연결  : 자석스위치(내부 풀업): 한쪽 D4(GPIO2), 다른 쪽 GND  → USE_PULLUP = true
 *            자석스위치(외부 풀업): 3V3 - 10kΩ - D4, 스위치 D4-GND → USE_PULLUP = false
 *            터치센서: S-D4, V-3V3, G-GND → USE_PULLUP = false (센서가 직접 HIGH/LOW 출력)
 * 시리얼   : 115200 bps
 * 입력 예시: 스위치 붙이기/떼기, 터치하기
 * 예상 출력: 입력 값 = 1 (HIGH: 떨어짐/터치 없음)  /  입력 값 = 0 (LOW: 붙음/터치)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 입력 핀, 풀업 사용 여부
 * 원본 대비: 원문은 본문 속 한 줄 코드(세미콜론 없음)뿐 → setup/loop를 붙여 실행 가능한 데모로 만듦.
 *            값 변화 시에만 출력(시리얼 폭주 방지).
 *            주의: D4(GPIO2)는 부팅 시 HIGH여야 하는 핀. 스위치가 붙은(LOW) 상태로 리셋하면 부팅 실패 가능.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int inputPin = 2;        // D4(GPIO2) 입력 핀 (교재 그대로)
const bool USE_PULLUP = true;  // true: pinMode(2, INPUT_PULLUP) / false: pinMode(2, INPUT)
// ===== [수정 구간 끝] =====

int lastValue = -1; // 이전 입력 값 (처음엔 -1이라 첫 값이 반드시 출력됨)

// 입력 핀 모드 설정
void setup() {
  Serial.begin(115200); // 통신속도 설정
  if (USE_PULLUP) {
    pinMode(inputPin, INPUT_PULLUP); // 교재 p.145: 내부 풀업 저항 사용
    Serial.println("pinMode(2, INPUT_PULLUP) - 내부 풀업");
  } else {
    pinMode(inputPin, INPUT);        // 교재 p.144/146: 외부 풀업 또는 터치센서
    Serial.println("pinMode(2, INPUT) - 외부 풀업/센서 출력");
  }
}

// 입력 값이 바뀔 때만 출력
void loop() {
  int value = digitalRead(inputPin); // 0(LOW) 또는 1(HIGH)
  if (value != lastValue) {
    Serial.print("입력 값 = ");
    Serial.print(value);
    if (value == HIGH) Serial.println(" (HIGH: 떨어짐/터치 없음)");
    else               Serial.println(" (LOW: 붙음/터치)");
    lastValue = value;
  }
  delay(20); // 간단한 채터링 완화
}
