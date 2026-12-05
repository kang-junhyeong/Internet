/*
 * ==================================================================
 * 코드명   : CH13_03_BT_SensorCtrl_Frame
 * 분류     : [수업] 교재 실험 13-3 (ESP8266_BT_Sensor_Ctrl) 기반 (PWM 범위 명시만 추가)
 * 구현 기능: 스마트폰 BT 앱에서 프레임 "@센서명#값!" 전송 → LED ON/OFF, RGB 색 제어,
 *            @GET#TMP! 요청 시 TMP36 온도를 "@TMP#30!" 형식으로 폰에 응답
 * 장/주차  : 13장 블루투스 / 12주
 * 출처     : 교재 p.386~393 (실험 13-3, 표 13.5, 그림 13.25~13.28)
 *            original_code/CH13/CH13-03_BT_SensorCtrl_Frame_book.txt
 * 준비 부품: NodeMCU 1, HC-06 1, TMP36 1, LED 1, 캐소드 공통 RGB LED 1, 1KΩ 4, 스마트폰
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : HC-06 VCC-3.3V, GND-GND, TXD → D6(GPIO12), RXD ← D7(GPIO13)
 *            LED D5(GPIO14)-1K-GND / RGB R=D1(GPIO5) G=D2(GPIO4) B=D3(GPIO0) 각 1K, COM=GND
 *            TMP36 1(Vcc)=3.3V, 2(출력)=A0, 3=GND
 * 시리얼   : 시리얼 모니터 115200 bps / HC-06 38400 bps
 *            ※ 앱(Serial Bluetooth Terminal) Settings > Send > Newline 은 "None" 권장. CR+LF 이면 '!' 뒤의 \r\n 이
 *              다음 프레임 앞에 붙어 indexOf('@')==0 검사에 실패할 수 있음(연속 전송 시), 남은 \r\n 을 읽느라 1초 대기.
 * 입력 예시: (앱에서) @LED#1!   @LED#0!   @RGB#255000000!   @GET#TMP!
 * 예상 출력: 시리얼 모니터: @RGB#255000000 /  RGB OK   |  @GET#TMP /  GET OK / TMP / @TMP#30!
 *            폰 앱: @TMP#30!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 핀, BT 속도 / [시험 수정 구간: 명령 처리]
 * 원본 대비: 1) setup()에 analogWriteRange(255) 추가 (교재 RGB 값 0~255 = 최대 밝기 보장)
 *            2) 핀·속도를 수정 구간으로 묶음. 그 외 로직 원문 그대로.
 *            (참고) readStringUntil('!') 는 '!' 를 떼고 반환 → frameStr 에 '!' 없음.
 *            '!' 가 안 오면 기본 타임아웃 1초 후 반환됨.
 * 검수 수정: (독립 검수 2026-12-05) 앱 줄 끝 설정 주의 문구 추가 — 코드 변경 없음
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <SoftwareSerial.h> //소프트웨어 시리얼 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RxPin 12 // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 13 // D7(GPIO13) 소프트웨어 시리얼 송신 핀 설정
const long BT_BAUD = 38400; // [실험 13-1]에서 설정된 통신속도

const int ledPin=14;   // D5 LED에 연결된 핀 번호 변수 정의
const int rLedPin= 5;  // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin= 4;  // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin= 0;  // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
const int tempPin = 0; // 온도센서와 연결된 핀 번호 변수 정의 (analogRead(0) = A0)
// ===== [수정 구간 끝] =====

SoftwareSerial Serial3(RxPin, TxPin); // SoftwareSerial 인스턴스 생성

boolean catchFrame=false; // BT로부터 온 수신 프레임 수신 여부를 결정하는 변수
String frameStr; // 수신 프레임 포맷에 해당하는 문자열을 저장하는 변수 선언
String sensorName; // 센서명에 해당하는 문자열을 저장하는 변수 선언
String sensorValue; // 센서명에 해당하는 센서 제어값을 저장하는 변수 선언

boolean getCatchFrame=false; // BT로부터 GET 프레임 수신 여부를 결정하는 변수
String  getSensorName; // GET 프레임 센서명에 해당하는 문자열을 저장하는 변수 선언

void setup() {
  pinMode(ledPin, OUTPUT); // LED를 출력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  Serial.begin(115200); // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  Serial3.begin(BT_BAUD); // BT와 시리얼 개방, [실험 13-1]에서 설정된 통신속도로 설정
  analogWriteRange(255); // [추가] PWM 범위 0~255 명시

  digitalWrite(ledPin, LOW);   //LED에 LOW 출력
  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력
}

// 센서명에 따라 LED / RGB 제어, GET 이면 응답 예약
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
   else if  (sensorName == "RGB") { // 센서명이 RGB인지 확인
     Serial.println(" RGB OK"); // 시리얼 모니터에 문자열 출력
     int redValue = sensorValue.substring(0,3).toInt(); // red 값을 가져옴
     int greenValue = sensorValue.substring(3,6).toInt(); // green 값을 가져옴
     int blueValue = sensorValue.substring(6).toInt(); // blue 값을 가져옴

     analogWrite(rLedPin, redValue);     //rLED에 red값 출력
     analogWrite(gLedPin, greenValue);  //gLED에 green값 출력
     analogWrite(bLedPin, blueValue);   //bLED에 blue값 출력
   }
   else if  (sensorName == "GET") { // 센서명이 값을 읽어오기 위한 GET인지 확인
     Serial.println(" GET OK"); // 시리얼 모니터에 문자열 출력
     getSensorName = sensorValue; // GET 프레임의 센서명을 가져옴
     getCatchFrame=true; // GET 프레임을 수신함
   }
   // ===== [명령 처리 끝] =====
}

//GET 프레임에 대한 응답 처리 (TMP36 온도 → "@TMP#값!")
void GetResponse(void){
   if (getSensorName == "TMP") { // GET 프레임의 센서명이 TMP인지 확인
     int getTempC= analogRead(tempPin); //아날로그 입력핀에서 AD값 읽음
     float voltage = getTempC*3.3/1023.0; // V 단위로 전압값 환산
     float tempC= voltage *100 - 50; // 온도로 환산

     String sendTmpBack="@TMP#"+(String) (int)tempC+"!"; //프레임 구성
     Serial.println(sendTmpBack); //온도를 시리얼 모니터에 출력
     Serial3.print(sendTmpBack); //온도를 BT 모듈에 전송
   }
}

// BT 수신('!' 까지) → 프레임 분해 → 실행 → GET 응답
void loop() {
  if (Serial3.available()>0) { // 수신버퍼에 수신 데이터가 있는지 확인 (BT로부터 수신)
    frameStr=Serial3.readStringUntil('!'); // 수신버퍼에서 '!' 문자까지 문자열을 읽어
                                           // 문자열 변수에 저장
    if(frameStr.indexOf('@') == 0) catchFrame=true; // 읽은 문자열이 시작문자로
                 // 시작하였는지 확인하고 확인되었으면 전송 프레임 수신을 설정
  }
  if(catchFrame == true) { //BT로부터 온 수신 프레임이 정상적으로 수신되었는지 확인
    Serial.println(frameStr); // 시리얼 모니터에 수신 프레임 출력
    //센서명을 읽어 냄
    sensorName = frameStr.substring(frameStr.indexOf('@')+1,frameStr.indexOf('#'));
    sensorValue= frameStr.substring(frameStr.indexOf('#')+1); //센서값 읽어 냄
    FrameAnalysis(); // 프레임 분석 함수 호출
    catchFrame=false; //BT로부터 온 수신 프레임 분석을 종료하고 초기화
  }
  if(getCatchFrame == true) { //BT로부터 GET 프레임이 정상적으로 수신되었는지 확인
    Serial.println(getSensorName); // 시리얼 모니터에 GET 프레임의 센서명 출력
    GetResponse(); //GET 프레임 처리 함수 호출

    getCatchFrame=false; //GET 프레임 처리를 종료하고 초기화
  }
}
