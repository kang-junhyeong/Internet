/*
 * ==================================================================
 * 코드명   : CH12_04_SerialRGB_singleValue
 * 분류     : [수업] 교재 실험 12-4 기반 (원문 그대로, 경고 주석만 추가)
 * 구현 기능: 시리얼 모니터에서 숫자 1문자 입력 → LED / 3색 LED 제어
 *            1:LED ON  2:LED OFF  3:RED  4:GREEN  5:BLUE  6:RGB OFF
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 교재 p.357~359 (실험 12-4, 그림 12.12), original_code/CH12/CH12-04_SerialRGB_singleValue_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 캐소드 공통 3색 RGB LED 1, 1KΩ 저항 4
 * 라이브러리: 없음
 * 핀 연결  : LED D5(GPIO14)-1K-GND / RGB R=D1(GPIO5), G=D2(GPIO4), B=D3(GPIO0) 각 1K, COM=GND
 * 시리얼   : 115200 bps, 줄 끝 "No line ending" (교재 지정)
 *            ※ "새 줄" 로 두면 '\n' 도 1바이트로 들어와 출력에 빈 줄이 하나 더 찍힘(동작은 같음)
 * 입력 예시: 1  /  3  /  6
 * 예상 출력: 1  (LED 켜짐)  /  3 (빨간색)  /  6 (RGB 꺼짐)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀 번호, 통신속도
 * 원본 대비: 원본 로직 그대로. (참고) GPIO0(D3)은 부팅 모드 핀 — 부팅 시 LOW 로 끌리면 업로드
 *            모드로 들어갈 수 있음(1K+LED 정도는 보통 문제없음). switch 에 default 없음(원문).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int ledPin=14; // D5 LED에 연결된 핀 번호 변수 정의
const int rLedPin= 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin= 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin= 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
const long SERIAL_BAUD = 115200; // 시리얼 모니터 통신속도
// ===== [수정 구간 끝] =====

volatile char data; // 수신 문자를 저장하기 위한 변수

void setup() {
  pinMode(ledPin, OUTPUT); // LED를 출력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  Serial.begin(SERIAL_BAUD); // 시리얼 개방, 통신속도 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력
}

// 마지막으로 받은 문자(data)에 따라 LED 출력
void loop() {
  switch(data) { // 읽어온 데이터에 따라 분기
    case '1' :
         digitalWrite(ledPin, HIGH); // LED 켜기
         break;
    case '2' :
         digitalWrite(ledPin, LOW); // LED 끄기
         break;
    case '3' : // 3색 LED 중 빨간색 켜기
       digitalWrite(rLedPin, HIGH);  //rLED 켜기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
         break;
    case '4' : // 3색 LED 중 초록색 켜기
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, HIGH);  //gLED 켜기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
         break;
    case '5' : // 3색 LED 중 파란색 켜기
       digitalWrite(rLedPin, LOW);  //rLED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, HIGH);  //bLED 켜기
       break;
    case '6' : // 3색 LED 끄기
       digitalWrite(rLedPin, LOW);  //LED 끄기
       digitalWrite(gLedPin, LOW);  //gLED 끄기
       digitalWrite(bLedPin, LOW);  //bLED 끄기
      break;
  }
}

// 수신버퍼에 데이터가 있을 때 마다 호출되는 콜백 함수 (ESP8266: loop() 끝날 때마다 검사)
void serialEvent(){
   data=Serial.read(); // 버퍼에서 1바이트 읽어오기
   Serial.println(data); // 시리얼 모니터에 값 출력
}
