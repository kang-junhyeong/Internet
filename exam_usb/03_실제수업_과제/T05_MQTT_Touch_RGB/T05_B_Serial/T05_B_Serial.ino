/*
 * ==================================================================
 * 코드명   : T05_B_Serial
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 5주(2)에서 MQTT 모니터링을 시리얼 출력으로 대체 (오프라인판)
 * 구현 기능: 시리얼 1 = 정방향, 2 = 역방향(기본 1). 터치 상승 에지마다 색 한 칸 이동
 *            (끄기0→빨강1→초록2→노랑3→파랑4→백색5). 매번 "[Progress] 터치 횟수", "[Text Log] 색" 출력.
 *            reset 입력 시 횟수 0, 색 끄기.
 * 장/주차  : 5장 디지털 입력 / 과제 5주(2)
 * 출처     : survey/TASKS.md 5.png, original_code/CH05/CH05-03_Touch_RGB_SerialEdge_book.txt
 * 준비 부품: NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1 + 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V3, G-GND / RGB R-D1(GPIO5), G-D2(GPIO4), B-D3(GPIO0) 각 220Ω, 공통(−)-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 1 / 2 / reset (+ 터치)
 * 예상 출력: (터치) 터치 횟수: 1, 색: 빨간색 → [Progress] 1 → [Text Log] 빨간색
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, RISING_EDGE, 기본 모드
 * 원본 대비: 과제 원문의 MQTT 발행 → Serial 출력으로 대체
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : 터치=LOW 모듈이면 상승 에지 = 손 뗄 때. 터치 순간 변화를 원하면 RISING_EDGE=false
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin = 2; // D4 터치센서
const int rLedPin = 5; // D1
const int gLedPin = 4; // D2
const int bLedPin = 0; // D3
const boolean RISING_EDGE = true; // true: LOW→HIGH (원문 상승 에지), false: HIGH→LOW
char choice = '1';                // 기본 모드
// ===== [수정 구간 끝] =====

boolean lastTouch = LOW;
boolean currentTouch = LOW;
int touchInputNum = 0;  // 터치 횟수 (누적)
int colorNum = 0;       // 색 번호 0~5
String color[] = {"끄기", "빨간색", "초록색", "노란색", "파란색", "백색"};

// RGB LED 색 표시 (0:끄기, 1:빨간색, 2:초록색, 3:노란색, 4:파란색, 5:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 4 : digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 5 : digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  lastTouch = digitalRead(touchSensorPin);
  Serial.println("\n1: 정방향(디폴트)  2: 역방향  reset: 초기화  (줄 끝 '새 줄')");
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    // ===== [시험 수정 구간: 명령 처리] =====
    if (in == "1" || in == "2") {
      choice = in.charAt(0);
      Serial.println(choice == '1' ? "정방향 모드" : "역방향 모드");
    } else if (in.equalsIgnoreCase("reset")) {
      touchInputNum = 0; colorNum = 0; RGBLED_Display(0);
      Serial.println("[Progress] 0");
      Serial.println("[Text Log] " + color[0]);
    } else if (in.length() > 0) {
      Serial.println("1 / 2 / reset 만 입력");
    }
    // ===== [명령 처리 끝] =====
  }

  currentTouch = digitalRead(touchSensorPin);
  boolean edge = RISING_EDGE ? (lastTouch == LOW && currentTouch == HIGH)
                             : (lastTouch == HIGH && currentTouch == LOW);
  if (edge) {
    touchInputNum++;
    if (choice == '1') colorNum = (colorNum + 1) % 6;
    else               colorNum = (colorNum + 5) % 6;
    RGBLED_Display(colorNum);
    Serial.println("터치 횟수: " + String(touchInputNum) + ", 색: " + color[colorNum]);
    Serial.println("[Progress] " + String(touchInputNum));   // MQTT Progress 판넬 대체
    Serial.println("[Text Log] " + color[colorNum]);         // MQTT Text Log 판넬 대체
  }
  lastTouch = currentTouch;
}
