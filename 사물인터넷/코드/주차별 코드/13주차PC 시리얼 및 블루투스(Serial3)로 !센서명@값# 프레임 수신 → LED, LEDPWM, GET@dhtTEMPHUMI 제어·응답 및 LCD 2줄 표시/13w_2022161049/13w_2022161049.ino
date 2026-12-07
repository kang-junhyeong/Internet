#include "DHT.h"
#include <LiquidCrystal_I2C.h>  // LCD 라이브러리 삽입
#include <SoftwareSerial.h>     //소프트웨어 시리얼 라이브러리 삽입

#define RxPin 12                       // D6(GPIO12) 소프트웨어 시리얼 수신 핀 설정
#define TxPin 13                       // D7(GPIO13) 소프트웨어 시리얼 송신 핀 설정
SoftwareSerial Serial3(RxPin, TxPin);  // SoftwareSerial 인스턴스 생성

#define lcdAddress 0x27  // lcd 주소 값
#define lcdColumns 16    // 열의 수
#define lcdRows 2        // 행의 수

const int ledPin = 14;  // LED에 연결된 핀 번호 변수 정의

const int DHTPin = 2;      // D4 DHT 센서에 연결된 핀 번호 변수 정의
#define DHTType DHT22      // DHT 타입 결정 DHT22
DHT dht(DHTPin, DHTType);  // DHT 객체 생성

boolean catchFrame = false;  // BT로부터 온 수신 프레임 수신 여부를 결정하는 변수
String frameStr;             // 수신 프레임 포맷에 해당하는 문자열을 저장하는 변수 선언
String sensorName;           // 센서명에 해당하는 문자열을 저장하는 변수 선언
String sensorValue;          // 센서명에 해당하는 센서 제어값을 저장하는 변수 선언

boolean getCatchFrame = false;  // BT로부터 GET 프레임 수신 여부를 결정하는 변수
String getSensorName;           // GET 프레임 센서명에 해당하는 문자열을 저장하는 변수 선언
boolean gethumiFrame = false;

LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);  // 인스턴스 생성
String InitMessage = "Welcome I2C LCD";                  // 초기메시지
int col, row;                                            // 시리얼 모니터로 입력받은 열, 행 값을 저장하는 변수
String message;                                          // 시리얼 모니터로 입력받은 문자열을 저장하는 변수



void setup() {
  Serial.begin(115200);  // 통신속도 설정
  pinMode(DHTPin, INPUT);
  Serial.println("DHT22 test!");
  dht.begin();  // DHT 센서 초기화

  pinMode(ledPin, OUTPUT);  // LED를 출력으로 설정
  Serial3.begin(115200);    // BT와 시리얼 개방, [실험 13-1]에서 설정된 통신속도로 설정

  digitalWrite(ledPin, LOW);  //LED에 LOW 출력
  analogWriteRange(1023);

  lcd.init();              // lcd 초기화
  lcd.backlight();         // 백라이트 켜기
  lcd.print(InitMessage);  // 초기메시지 문자열 출력
}
void FrameAnalysis() {
  if (sensorName == "LED") {    // 센서명이 LED인지 확인
    Serial.println(" LED OK");  // 시리얼 모니터에 문자열 출력
    lcd.clear();
    lcd.print("SENSOR: ");
    lcd.print(sensorName);

    if (sensorValue == "ON") {  // 읽어온 데이터에 따라 분기
        digitalWrite(ledPin, HIGH);  // LED 끄기
        lcd.setCursor(0, 1);
        lcd.print("VALUE: ");
        lcd.print("ON");
        }
    else if(sensorValue == "OFF"){
        digitalWrite(ledPin, LOW);  // LED 켜기
        lcd.setCursor(0, 1);
        lcd.print("VALUE: ");
        lcd.print("OFF");
    }
  } else if (sensorName == "LEDPWM") {  // 센서명이 RGB인지 확인
    Serial.println(" LEDPWM OK");       // 시리얼 모니터에 문자열 출력
    int pwmValue = sensorValue.toInt();
    analogWrite(ledPin, pwmValue);
    lcd.clear();
    lcd.print("SENSOR: ");
    lcd.print(sensorName);
    lcd.setCursor(0, 1);
    lcd.print("VALUE: ");
    lcd.print((String)pwmValue);

  } else if (sensorName == "GET") {  // 센서명이 값을 읽어오기 위한 GET인지 확인
    Serial.println(" GET OK");       // 시리얼 모니터에 문자열 출력
    getSensorName = sensorValue;     // GET 프레임의 센서명을 가져옴
    lcd.clear();
    lcd.print("SENSOR: ");
    lcd.print(getSensorName);
    if(sensorValue=="dhtTEMP") {           // 읽어온 데이터에 따라 분기
        getCatchFrame = true;  // GET 프레임을 수신함
    }
    else if(sensorValue=="dhtHUMI"){
        gethumiFrame = true;  // GET 프레임을 수신함
    }
  }
}

void GetResponse(void) {             //GET 프레임에 대한 응답 처리
  if (getSensorName == "dhtTEMP") {  // GET 프레임의 센서명이 TMP인지 확인
    float t = dht.readTemperature();

    if (!isnan(t)) {
      String sendTmpBack = "!dhtTEMP@" + (String)(int)t + "#";  //프레임 구성
      Serial.println(sendTmpBack);                          //온도를 시리얼 모니터에 출력
      Serial3.print(sendTmpBack);                           //온도를 BT 모듈에 전송
      lcd.setCursor(0, 1);
      lcd.print("VALUE: ");
      lcd.print((String)(int)t+"'C");
    } else {
      Serial.println("DHT 센서 읽기 실패 !");
      Serial3.print("DHT 센서 읽기 실패 !");
    }
  }
}
void GethumiResponse(void) {                  //GET 프레임에 대한 응답 처리
  if (getSensorName == "dhtHUMI") {           // GET 프레임의 센서명이 TMP인지 확인
    float h = dht.readHumidity();
    if (!isnan(h)) {
      String sendTmpBack = "!dhtHUMI@" + (String)(int)h + "#";  //프레임 구성
      Serial.println(sendTmpBack);                          //온도를 시리얼 모니터에 출력
      Serial3.print(sendTmpBack);                           //온도를 BT 모듈에 전송
      lcd.setCursor(0, 1);
      lcd.print("VALUE: ");
      lcd.print((String)(int)h);

    } else {
      Serial.println("DHT 센서 읽기 실패 !");
      Serial3.print("DHT 센서 읽기 실패 !");
    }
  }
}


void loop() {
  if (Serial3.available() > 0) {                        // 수신버퍼에 수신 데이터가 있는지 확인 (BT로부터 수신)
    frameStr = Serial3.readStringUntil('#');            // 수신버퍼에서 '#' 문자까지 문자열을 읽어
                                                        // 문자열 변수에 저장
    if (frameStr.indexOf('!') == 0) catchFrame = true;  // 읽은 문자열이 시작문자로
                                                        // 시작하였는지 확인하고 확인되었으면 전송 프레임 수신을 설정
  }

  if (catchFrame == true) {    //BT로부터 온 수신 프레임이 정상적으로 수신되었는지 확인
    Serial.println(frameStr);  // 시리얼 모니터에 수신 프레임 출력
    //센서명을 읽어 냄
    sensorName = frameStr.substring(frameStr.indexOf('!') + 1, frameStr.indexOf('@'));
    //센서값 읽어 냄
    sensorValue = frameStr.substring(frameStr.indexOf('@') + 1);
    FrameAnalysis();     // 프레임 분석 함수 호출
    catchFrame = false;  //BT로부터 온 수신 프레임 분석을 종료하고 초기화
  }

  if (getCatchFrame == true) {      //BT로부터 GET 프레임이 정상적으로 수신되었는지 확인
    Serial.println(getSensorName);  // 시리얼 모니터에 GET 프레임의 센서명 출력
    GetResponse();                  //GET 프레임 처리 함수 호출

    getCatchFrame = false;  //GET 프레임 처리를 종료하고 초기화
  }
  if (gethumiFrame == true) {       //BT로부터 GET 프레임이 정상적으로 수신되었는지 확인
    Serial.println(getSensorName);  // 시리얼 모니터에 GET 프레임의 센서명 출력
    GethumiResponse();              //GET 프레임 처리 함수 호출

    gethumiFrame = false;  //GET 프레임 처리를 종료하고 초기화
  }
}