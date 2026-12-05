/*
 * ==================================================================
 * 코드명   : IO02_TouchRGBCycle
 * 분류     : [자체] 복합 응용 (교재 실험 5-2 터치→RGB 확장)
 * 구현 기능: 터치할 때마다 RGB LED 색이 순서대로 바뀜 (8가지: OFF,RED,GREEN,BLUE,YELLOW,CYAN,MAGENTA,WHITE)
 *            시리얼로 방향 변경: F = 정방향(0→1→2…), R = 역방향(7→6→5…)
 *            시리얼로 숫자 0~7 입력하면 해당 색으로 바로 이동, S = 현재 상태 출력
 * 장/주차  : 5장 디지털 입력 + 4장 RGB 출력 / 복합
 * 출처     : 자체 제작 (참고: CH05_02_Touch_RGB, CH05_03_Touch_RGB_SerialEdge 의 RGBLED_Display 구조)
 * 준비 부품: NodeMCU 1, 터치센서 1, RGB LED(캐소드 공통) 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  :
 *   | 부품      | 부품 핀 | NodeMCU          |
 *   |-----------|---------|------------------|
 *   | 터치센서  | SIG     | D4 (GPIO2)       |
 *   | RGB LED   | R       | D1 (GPIO5) -220Ω |
 *   |           | G       | D2 (GPIO4) -220Ω |
 *   |           | B       | D3 (GPIO0) -220Ω |
 *   |           | 공통(-) | GND              |
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: R   /   F   /   5   /   S
 * 예상 출력: 방향 변경 → 역방향(R)
 *            터치 3회 → 색 2 : GREEN (역방향)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, PRESSED, 색 개수(COLOR_NUM)
 * 원본 대비: 해당 없음(자체 제작)
 * 검수 수정: PRESSED 기본값 HIGH→LOW (교재 5장 [확정] IM120710023 터치센서는 터치 시 LOW. 기존 HIGH는 터치센서에서 반대로 동작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin = 2; // D4 터치센서
#define PRESSED LOW           // 터치센서(IM120710023, 터치=LOW) / 푸시버튼(핀-GND, 내부 풀업) 모두 LOW. 누르면 HIGH가 되는 입력만 HIGH
const int rLedPin = 5;        // D1 빨강
const int gLedPin = 4;        // D2 초록
const int bLedPin = 0;        // D3 파랑
const int COLOR_NUM = 8;      // 사용할 색 개수 (4로 바꾸면 교재처럼 OFF/R/G/B 만)
const unsigned long DEBOUNCE_MS = 50; // 채터링 무시 시간(ms)
// ===== [수정 구간 끝] =====

// 색 표 (번호별 R, G, B 켜짐 여부)
String colorName[8] = {"OFF", "RED", "GREEN", "BLUE", "YELLOW", "CYAN", "MAGENTA", "WHITE"};
int rTable[8] = {0, 1, 0, 0, 1, 0, 1, 1};
int gTable[8] = {0, 0, 1, 0, 1, 1, 0, 1};
int bTable[8] = {0, 0, 0, 1, 0, 1, 1, 1};

int colorNum = 0;            // 현재 색 번호
boolean forward = true;      // true: 정방향, false: 역방향
int touchInputNum = 0;       // 터치 횟수
boolean lastTouch = !PRESSED;          // 이전 터치 상태
unsigned long lastChangeTime = 0;      // 마지막 상태 변화 시간

// 번호에 맞는 색 출력
void RGBLED_Display(int Num) {
  digitalWrite(rLedPin, rTable[Num]);
  digitalWrite(gLedPin, gTable[Num]);
  digitalWrite(bLedPin, bTable[Num]);
}

// 현재 방향 문자열
String dirString() {
  return forward ? "정방향" : "역방향";
}

void setup() {
  Serial.begin(115200);
  if (PRESSED == LOW) pinMode(touchSensorPin, INPUT_PULLUP);
  else pinMode(touchSensorPin, INPUT);
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  RGBLED_Display(0);         // 처음엔 꺼짐

  Serial.println();
  Serial.println("===== 터치 → RGB 색 순환 =====");
  Serial.println("F: 정방향, R: 역방향, 0~" + String(COLOR_NUM - 1) + ": 색 직접 선택, S: 상태");
}

void loop() {
  // 1) 터치 에지 검출
  boolean currentTouch = digitalRead(touchSensorPin);
  if (currentTouch != lastTouch && millis() - lastChangeTime >= DEBOUNCE_MS) {
    lastChangeTime = millis();
    lastTouch = currentTouch;
    if (currentTouch == PRESSED) {   // 누르는 순간
      touchInputNum++;
      if (forward) colorNum = (colorNum + 1) % COLOR_NUM;              // 0→1→…→끝→0
      else         colorNum = (colorNum - 1 + COLOR_NUM) % COLOR_NUM;  // 0→끝→…→1→0
      RGBLED_Display(colorNum);
      Serial.println("터치 " + String(touchInputNum) + "회 → 색 " + String(colorNum) + " : "
                     + colorName[colorNum] + " (" + dirString() + ")");
    }
  }

  // 2) 시리얼 명령
  if (Serial.available()) {
    String rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    rcvString.toUpperCase();
    if (rcvString == "F") {
      forward = true;
      Serial.println("방향 변경 → 정방향(F)");
    } else if (rcvString == "R") {
      forward = false;
      Serial.println("방향 변경 → 역방향(R)");
    } else if (rcvString == "S") {
      Serial.println("[상태] 색 " + String(colorNum) + " : " + colorName[colorNum]
                     + " / " + dirString() + " / 터치 " + String(touchInputNum) + "회");
    } else if (rcvString.length() == 1 && rcvString[0] >= '0' && rcvString[0] < '0' + COLOR_NUM) {
      colorNum = rcvString.toInt();
      RGBLED_Display(colorNum);
      Serial.println("색 직접 선택 → " + String(colorNum) + " : " + colorName[colorNum]);
    } else if (rcvString.length() > 0) {
      Serial.println("알 수 없는 명령: " + rcvString);
    }
  }
}
