/*
 * ==================================================================
 * 코드명   : CH05_X03_Touch_RGB_SerialDirection
 * 분류     : [자체] 보충 — 과제 5주(2) 로직의 MQTT 없는 시리얼 버전
 * 구현 기능: 시리얼 "1" = 정방향, "2" = 역방향 선택. 터치센서 상승 에지마다 RGB LED를
 *            끄기(0)→빨강(1)→초록(2)→노랑(3)→파랑(4)→백색(5)→끄기… (역방향은 반대) 순으로 바꾸고
 *            터치 횟수와 색 이름을 시리얼에 출력 (Progress/Text Log 패널 대체)
 * 장/주차  : 5장 디지털 입력 / 5주 (과제 5주(2))
 * 출처     : 자체 제작 (task/5.png 과제 5주(2) 요구사항 + CH05-07 color[] 배열·RGBLED_Display 구조)
 * 준비 부품: NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 RGB LED 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V3, G-GND / RGB R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline) (과제 지시. trim()으로 '\r'도 처리)
 * 입력 예시: 1  /  2
 * 예상 출력: 방향 설정: 정방향(끄기→빨강→초록→노랑→파랑→백색)
 *            터치 횟수: 1, 색 번호: 1, 색: 빨간색
 * 인터넷   : 불필요 (원 과제는 MQTT 발행 포함 — 발행 부분만 Serial 출력으로 대체)
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 에지 종류, 색 배열 / [시험 수정 구간: 명령 처리]
 * 원본 대비: 해당 없음(자체 제작). 터치센서(액티브 LOW)의 상승 에지 = 손을 뗄 때.
 *            누르는 순간에 바꾸려면 USE_RISING_EDGE=false (교재 5-2와 같은 하강 에지).
 *            MQTT판: color 출력 위치에서 client.publish(토픽, 색) 호출하면 과제 원형이 됨.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin = 2; // D4 터치센서
const int rLedPin = 5;        // D1 빨강
const int gLedPin = 4;        // D2 초록
const int bLedPin = 0;        // D3 파랑
const bool USE_RISING_EDGE = true; // 과제: 상승 에지(LOW→HIGH). false면 하강 에지
const int COLOR_COUNT = 6;
String color[] = {"끄기", "빨간색", "초록색", "노란색", "파란색", "백색"};
// ===== [수정 구간 끝] =====

boolean lastTouch = HIGH;    // 이전 터치 상태 (터치 없음 = HIGH)
boolean currentTouch = HIGH; // 현재 터치 상태
int colorNum = 0;            // 현재 색 번호(0~5)
int touchCount = 0;          // 누적 터치 횟수
int direction = 1;           // 1=정방향, -1=역방향
String StringPayload = "";   // 시리얼 수신 문자열
boolean catchFrame = false;  // 한 줄 수신 완료

// 번호에 맞는 색 출력 (0:끄기 1:빨강 2:초록 3:노랑 4:파랑 5:백색)
void RGBLED_Display(int Num) {
  switch (Num) {
    case 0: digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 1: digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, LOW);  break;
    case 2: digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break;
    case 3: digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, LOW);  break; // 노랑 = R+G
    case 4: digitalWrite(rLedPin, LOW);  digitalWrite(gLedPin, LOW);  digitalWrite(bLedPin, HIGH); break;
    case 5: digitalWrite(rLedPin, HIGH); digitalWrite(gLedPin, HIGH); digitalWrite(bLedPin, HIGH); break; // 백색 = R+G+B
  }
}

// 시리얼 명령 처리: "1" 정방향, "2" 역방향
void handleCommand(String cmd) {
  // ===== [시험 수정 구간: 명령 처리] =====
  if (cmd == "1") {
    direction = 1;
    Serial.println("방향 설정: 정방향(끄기→빨강→초록→노랑→파랑→백색)");
  } else if (cmd == "2") {
    direction = -1;
    Serial.println("방향 설정: 역방향(끄기→백색→파랑→노랑→초록→빨강)");
  } else {
    Serial.println("1(정방향) 또는 2(역방향)를 입력하세요");
  }
  // ===== [수정 구간 끝] =====
}

// 핀 설정, 안내 출력
void setup() {
  pinMode(touchSensorPin, INPUT); // 터치센서 출력(터치 없음 HIGH, 터치 LOW)
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);
  Serial.begin(115200);
  Serial.println();
  Serial.println("과제 5주(2) 시리얼판: 1=정방향, 2=역방향 (줄 끝 '새 줄'). 기본 정방향");
  lastTouch = digitalRead(touchSensorPin);
}

// 시리얼 한 줄 수신 + 터치 에지마다 색 변경
void loop() {
  // 1) 시리얼 한 줄 수신 ('\n'까지)
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch != '\n') StringPayload += ch;
    else catchFrame = true;
  }
  if (catchFrame) {
    StringPayload.trim();
    if (StringPayload.length() > 0) handleCommand(StringPayload);
    StringPayload = "";
    catchFrame = false;
  }

  // 2) 터치 에지 검출
  currentTouch = digitalRead(touchSensorPin);
  bool edge = USE_RISING_EDGE ? (lastTouch == LOW && currentTouch == HIGH)   // 상승 에지
                              : (lastTouch == HIGH && currentTouch == LOW);  // 하강 에지
  if (edge) {
    touchCount++;
    colorNum = (colorNum + direction + COLOR_COUNT) % COLOR_COUNT; // 순환(음수 방지)
    RGBLED_Display(colorNum);
    Serial.print("터치 횟수: ");
    Serial.print(touchCount);
    Serial.print(", 색 번호: ");
    Serial.print(colorNum);
    Serial.print(", 색: ");
    Serial.println(color[colorNum]);
    delay(30); // 간단한 채터링 방지
  }
  lastTouch = currentTouch;
}
