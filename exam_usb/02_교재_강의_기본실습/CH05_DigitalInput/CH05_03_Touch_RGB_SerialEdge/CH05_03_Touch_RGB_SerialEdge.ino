/*
 * ==================================================================
 * 코드명   : CH05_03_Touch_RGB_SerialEdge
 * 분류     : [수업] 교재 실험 5-3 기반 (교재 전용)
 * 구현 기능: 터치 입력 시점(1=하강 에지, 2=상승 에지, 3=양쪽 에지)을 시리얼로 선택, 입력 때마다 RGB 색 변경
 * 장/주차  : 5장 디지털 입력 / 5주
 * 출처     : 교재 p.154~156 (실험 5-3, ESP8266_SerialMonitorInput_RGBLED_TouchSensor)
 *            original_code/CH05/CH05-03_Touch_RGB_SerialEdge_book.txt
 * 준비 부품: NodeMCU 1, 터치센서 IM120710023 1, 캐소드 공통형 RGB LED 1, 220Ω 3
 * 라이브러리: 없음
 * 핀 연결  : 터치 S-D4(GPIO2), V-3V3, G-GND / RGB R-220Ω-D1, G-220Ω-D2, B-220Ω-D3, COM-GND
 * 시리얼   : 115200 bps, 교재 지시 "No line ending"(line ending 없음). (본 판은 "새 줄"이어도 동작)
 * 입력 예시: 1  /  2  /  3
 * 예상 출력: setup에서 메뉴 출력 후, 선택한 에지에서 RGB 색 변경(시리얼에 색 이름 출력 없음 — 원문)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, 기본 선택(choice)
 * 원본 대비: 원문은 Serial.read()한 1바이트를 무조건 choice에 넣음 → "새 줄" 설정이면 '\n'이 choice를 덮어
 *            에지 처리가 멈춤. '1'~'3'일 때만 choice에 넣도록 if 한 줄 추가(No line ending일 때 동작은 원문과 같음).
 *            "=====" 구분선 '=' 개수는 원문 판독 한계로 근사(45개). 그 외 로직 변경 없음.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int touchSensorPin=2; // D4 터치센서에 연결된 핀 번호 변수 정의
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
char choice='1'; // 디폴트 값(하강에지에서 색변화)
// ===== [수정 구간 끝] =====

boolean lastTouch=LOW; //이전 터치스위치 상태
boolean currentTouch=LOW; //현재 터치스위치 상태
int touchInputNum=0; //터치센서 입력 횟수를 저장하는 변수 선언

// 핀 설정, RGB 끄기, 시리얼 메뉴 출력
void setup() {
  pinMode(touchSensorPin, INPUT); // 터치센서를 입력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력 (rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력 (gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력 (bLED 끄기)
  Serial.begin(115200); // 시리얼모니터와 통신속도 설정
  Serial.println("============================================="); // 문자열 출력
  Serial.println("1. 하강에지 (falling edge), 디폴트 "); // 문자열 출력
  Serial.println("2. 상승에지 (Rising edge)"); // 문자열 출력
  Serial.println("3. 상승과 하강에지 (change) "); // 문자열 출력
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)"); // 문자열 출력
  Serial.println("============================================="); // 문자열 출력
}

// 번호에 맞는 색 출력 (0:꺼짐, 1:빨강, 2:초록, 3:파랑)
void RGBLED_Display(int Num){
  switch (Num) {
    case 0 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
     break;
    case 1 :
       digitalWrite(rLedPin, HIGH);  //rLED 켜기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
     break;
    case 2 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, HIGH);  //gLED 켜기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
     break;
    case 3 :
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, HIGH);  //bLED 켜기
     break;
  }
}

// 시리얼로 에지 선택을 받고, 상태가 바뀌면 선택한 에지일 때 색 번호 증가
void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    char ch = Serial.read(); //수신 버퍼에서 1바이트 읽어오기
    if (ch >= '1' && ch <= '3') choice = ch; // [추가] '\n','\r' 등은 무시 (원문: choice = Serial.read();)
  }

  currentTouch=digitalRead(touchSensorPin); //현재 터치스위치 상태 읽음
  if (currentTouch != lastTouch) { // 현재 상태가 이전 상태와 다르면
    switch (choice) {
      case '1' : if (!currentTouch) touchInputNum++; // 하강 에지(HIGH→LOW)
               break;
      case '2' : if (currentTouch) touchInputNum++;  // 상승 에지(LOW→HIGH)
               break;
      case '3' : touchInputNum++;                    // 양쪽 에지(change)
               break;
    }
    if(touchInputNum == 4) touchInputNum=0; // 터치입력이 4의 배수이면 초기화
    RGBLED_Display(touchInputNum); //RGB LED에 순차적으로 HIGH 출력
                                   //(0:끄기, 1:빨간색, 2:초록색, 3:파란색)
  }
  lastTouch=currentTouch; //이전 터치스위치 상태를 현재 터치스위치 상태로 변경
}
