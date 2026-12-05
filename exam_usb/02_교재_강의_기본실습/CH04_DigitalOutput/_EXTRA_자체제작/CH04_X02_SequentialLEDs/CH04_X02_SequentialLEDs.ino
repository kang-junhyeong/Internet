/*
 * ==================================================================
 * 코드명   : CH04_X02_SequentialLEDs
 * 분류     : [자체] 보충 — LED 여러 개 순차 점등 (배열 + millis)
 * 구현 기능: LED 4개를 패턴에 따라 차례로 켬. 시리얼 '1'=한 방향 이동, '2'=왕복, '3'=하나씩 누적 켜기
 * 장/주차  : 4장 디지털 출력 / 4주
 * 출처     : 자체 제작 (CH04-02 millis 패턴 + CH04-04 순차 제어 응용)
 * 준비 부품: NodeMCU 1, LED 4, 220Ω 4
 * 라이브러리: 없음
 * 핀 연결  : 각 핀 - 220Ω - LED(+) / LED(-) - GND (정논리)
 *            LED0 D5(GPIO14), LED1 D6(GPIO12), LED2 D7(GPIO13), LED3 D0(GPIO16)
 *            (D3/D4/D8은 부팅 관련 핀이라 피함. RGB(D1~D3)와도 겹치지 않음)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 ('1'~'3' 이외 문자는 무시)
 * 입력 예시: 1  /  2  /  3
 * 예상 출력: 패턴 1: 한 방향 이동 / LED 0 ON / LED 1 ON / ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED 핀 배열, 간격, 기본 패턴
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPins[] = {14, 12, 13, 16};  // D5, D6, D7, D0
const int LED_COUNT = 4;                 // 위 배열 개수와 맞출 것
const unsigned long STEP_INTERVAL = 300; // 한 칸 이동 간격(ms)
char pattern = '1';                      // 기본 패턴
// ===== [수정 구간 끝] =====

unsigned long lastTime = 0; // 이전 이동 시각
int pos = 0;                // 현재 위치
int dir = 1;                // 왕복 방향(+1/-1)

// 모든 LED 끄기
void allOff() {
  for (int i = 0; i < LED_COUNT; i++) digitalWrite(ledPins[i], LOW);
}

// 패턴 이름 출력 후 처음부터 다시 시작
void startPattern(char p) {
  pattern = p;
  pos = 0;
  dir = 1;
  allOff();
  if (p == '1') Serial.println("패턴 1: 한 방향 이동");
  if (p == '2') Serial.println("패턴 2: 왕복 이동");
  if (p == '3') Serial.println("패턴 3: 하나씩 누적 켜기");
}

// 핀 설정, 메뉴 출력
void setup() {
  for (int i = 0; i < LED_COUNT; i++) pinMode(ledPins[i], OUTPUT);
  Serial.begin(115200);
  Serial.println();
  Serial.println("1=한 방향, 2=왕복, 3=누적 켜기 를 입력하세요");
  startPattern(pattern);
}

// 시리얼로 패턴 변경 + 간격마다 한 칸 진행
void loop() {
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch >= '1' && ch <= '3') startPattern(ch); // '\n','\r'은 무시
  }

  if (millis() - lastTime < STEP_INTERVAL) return; // 아직 시간 안 됨
  lastTime = millis();

  if (pattern == '1') {          // 한 방향: 0→1→2→3→0...
    allOff();
    digitalWrite(ledPins[pos], HIGH);
    Serial.print("LED "); Serial.print(pos); Serial.println(" ON");
    pos = (pos + 1) % LED_COUNT;
  }
  else if (pattern == '2') {     // 왕복: 0→1→2→3→2→1→0...
    allOff();
    digitalWrite(ledPins[pos], HIGH);
    Serial.print("LED "); Serial.print(pos); Serial.println(" ON");
    if (pos == LED_COUNT - 1) dir = -1;
    if (pos == 0) dir = 1;
    pos += dir;
  }
  else if (pattern == '3') {     // 누적: 하나씩 켜지다가 다 켜지면 모두 끄고 다시
    if (pos < LED_COUNT) {
      digitalWrite(ledPins[pos], HIGH);
      Serial.print("LED 0~"); Serial.print(pos); Serial.println(" ON");
      pos++;
    } else {
      allOff();
      Serial.println("모두 OFF");
      pos = 0;
    }
  }
}
