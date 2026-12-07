const int ledPin = 14;  // LED에 연결된 핀 번호 변수 정의
const int rLedPin = 5;  // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4;  // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0;  // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의

volatile boolean catchFrame = false;  //전송 프레임 수신 여부를 결정하는 변수
String frameStr;             // 전송 프레임 포맷에 해당하는 문자열을 저장하는 변수 선언
String sensorName;                    // 센서명에 해당하는 문자열을 저장하는 변수 선언
String sensorValue;                   // 센서명에 해당하는 센서 제어값을 저장하는 변수 선언

void setup() {
  pinMode(ledPin, OUTPUT);   // LED를 출력으로 설정
  pinMode(rLedPin, OUTPUT);  // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT);  // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT);  // bLED를 출력으로 설정

  Serial.begin(115200);  // 시리얼 개방, 통신속도 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력
}

void FrameAnalysis() {
  if (sensorName == "LED") {         // 센서명이 LED인지 확인
    Serial.println(" LED OK");       // 시리얼 모니터에 문자열 출력
    int data = sensorValue.toInt();  //센서 제어 값을 가져옴

    switch (data) {  // 읽어온 데이터에 따라 분기
      case 0:
        digitalWrite(ledPin, LOW);  // LED 끄기
        break;
      case 1:
        digitalWrite(ledPin, HIGH);  // LED 켜기
        break;
    }
  } else if (sensorName == "RGB") {                        // 센서명이 RGB인지 확인
    Serial.println(" RGB OK");                             // 시리얼 모니터에 문자열 출력
    int redValue = sensorValue.substring(0, 3).toInt();    // red 값을 가져옴
    int greenValue = sensorValue.substring(3, 6).toInt();  // green 값을 가져옴
    int blueValue = sensorValue.substring(6).toInt();      // blue 값을 가져옴
    analogWrite(rLedPin, redValue);                        //rLED에 red값 출력
    analogWrite(gLedPin, greenValue);                      //gLED에 green값 출력
    analogWrite(bLedPin, blueValue);                       //bLED에 blue값 출력
  }
}

void loop() {
  if (catchFrame == true) {  //전송 프레임이 정상적으로 수신되었는지 확인
    //센서명을 읽어 냄
    sensorName = frameStr.substring(frameStr.indexOf('@') + 1, frameStr.indexOf('#'));
    //센서값 읽어 냄
    sensorValue = frameStr.substring(frameStr.indexOf('#') + 1, frameStr.indexOf('!'));

    FrameAnalysis();     // 프레임 분석 함수 호출
    catchFrame = false;  //전송 프레임 분석을 종료하고 초기화
  }
}

void serialEvent() {                                  // 수신버퍼에 데이터가 있을 때마다 호출되는 콜백 함수
  frameStr = Serial.readStringUntil('\n');            // 수신버퍼에서 '\n' 문자까지 문자열을 읽어
                                                      // '\n' 문자전 까지 문자열 변수에 저장
  if (frameStr.indexOf('@') == 0) catchFrame = true;  // 읽은 문자열이 시작문자로
                                                      // 시작하는지 확인하고 확인되었으면 전송 프레임 수신을 설정
}