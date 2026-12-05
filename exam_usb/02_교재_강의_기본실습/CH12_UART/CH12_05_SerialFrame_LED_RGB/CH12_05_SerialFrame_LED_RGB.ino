/*
 * ==================================================================
 * 코드명   : CH12_05_SerialFrame_LED_RGB
 * 분류     : [수업] 교재 실험 12-5 기반 (volatile String 수정, PWM 범위 명시)
 * 구현 기능: 사용자 전송 프레임 "@센서명#값!" 으로 LED ON/OFF, RGB LED 색 제어
 *            @LED#1! = LED 켜기, @LED#0! = 끄기, @RGB#rrrgggbbb! (각 000~255)
 * 장/주차  : 12장 시리얼 통신 / 12주
 * 출처     : 교재 p.359~362 (실험 12-5, 그림 12.13), original_code/CH12/CH12-05_SerialFrame_LED_RGB_book.txt
 * 준비 부품: NodeMCU 1, LED 1, 캐소드 공통 3색 RGB LED 1, 1KΩ 저항 4
 * 라이브러리: 없음
 * 핀 연결  : LED D5(GPIO14)-1K-GND / RGB R=D1(GPIO5), G=D2(GPIO4), B=D3(GPIO0) 각 1K, COM=GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: @LED#1!   @LED#0!   @RGB#255000000!   @RGB#000000255!
 * 예상 출력:  LED OK   /   RGB OK
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀 번호, 통신속도 / [시험 수정 구간: 명령 처리] → 센서명 추가
 * 원본 대비: 1) "volatile String frameStr" → "String frameStr" (volatile String 은 substring/indexOf
 *               호출 시 컴파일 오류. serialEvent 는 loop 사이에 호출되므로 volatile 불필요)
 *            2) setup()에 analogWriteRange(255) 추가 — 교재 값 0~255 가 코어 버전과 관계없이
 *               최대 밝기가 되도록 명시 (코어 3.x 기본 255, 2.x 기본 1023)
 *            그 외 로직(프레임 분해, FrameAnalysis) 원문 그대로.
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

volatile boolean catchFrame=false; //전송 프레임 수신 여부를 결정하는 변수
String frameStr; // 전송 프레임 포맷에 해당하는 문자열을 저장하는 변수 선언 (교재: volatile String → 수정)
String sensorName; // 센서명에 해당하는 문자열을 저장하는 변수 선언
String sensorValue; // 센서명에 해당하는 센서 제어값을 저장하는 변수 선언

void setup() {
  pinMode(ledPin, OUTPUT); // LED를 출력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  Serial.begin(SERIAL_BAUD); // 시리얼 개방, 통신속도 설정
  analogWriteRange(255); // [추가] PWM 범위 0~255 명시 (교재 RGB 값 범위와 일치)

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력
}

// 센서명(sensorName)에 따라 센서 제어값(sensorValue) 적용
void FrameAnalysis() {
   // ===== [시험 수정 구간: 명령 처리] =====
   if (sensorName == "LED") { // 센서명이 LED인지 확인
     Serial.println(" LED OK"); // 시리얼 모니터에 문자열 출력
     int data = sensorValue.toInt(); //센서 제어 값을 가져옴

     switch (data) { // 읽어온 데이터에 따라 분기
       case 0 :
         digitalWrite(ledPin, LOW); // LED 끄기
         break;
       case 1 :
         digitalWrite(ledPin, HIGH); // LED 켜기
         break;
     }
   }
   else if (sensorName == "RGB") { // 센서명이 RGB인지 확인
     Serial.println(" RGB OK"); // 시리얼 모니터에 문자열 출력
     int redValue = sensorValue.substring(0,3).toInt(); // red 값을 가져옴
     int greenValue = sensorValue.substring(3,6).toInt(); // green 값을 가져옴
     int blueValue = sensorValue.substring(6).toInt(); // blue 값을 가져옴
     analogWrite(rLedPin, redValue);     //rLED에 red값 출력
     analogWrite(gLedPin, greenValue);  //gLED에 green값 출력
     analogWrite(bLedPin, blueValue);   //bLED에 blue값 출력
   }
   // ===== [명령 처리 끝] =====
}

// 프레임 수신 완료 시 '@'~'#' = 센서명, '#'~'!' = 값 으로 분해
void loop() {
  if(catchFrame == true) { //전송 프레임이 정상적으로 수신되었는지 확인
    //센서명을 읽어 냄
    sensorName = frameStr.substring(frameStr.indexOf('@')+1,frameStr.indexOf('#'));
    //센서값 읽어 냄
    sensorValue = frameStr.substring(frameStr.indexOf('#')+1,frameStr.indexOf('!'));
    FrameAnalysis(); // 프레임 분석 함수 호출
    catchFrame=false; //전송 프레임 분석을 종료하고 초기화
  }
}

// 수신버퍼에 데이터가 있을 때마다 호출되는 콜백 함수
void serialEvent(){
  frameStr=Serial.readStringUntil('\n'); // 수신버퍼에서 '\n' 문자까지 문자열을 읽어
                                        // '\n' 문자전 까지 문자열 변수에 저장
  if(frameStr.indexOf('@') == 0) catchFrame=true; // 읽은 문자열이 시작문자로
                    // 시작하는지 확인하고 확인되었으면 전송 프레임 수신을 설정
}
