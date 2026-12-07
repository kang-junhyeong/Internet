#include <Servo.h>        //서보 라이브러리 삽입
Servo myServo;            // myServo 객체 생성
const int servoPin = 13;  // D7 서보에 연결된 핀 번호 변수 정의
const int varRPin = 0;    // 가변저항과 연결된 핀번호 변수 정의
int adcRValue;            // 가변저항 값을 ADC한 값을 저장하는 변수 선언
int pos = 0;              //서보 위치 값을 저장하는 변수 선언
void setup() {
  pinMode(servoPin, OUTPUT);            // servo를 출력으로 설정
  myServo.attach(servoPin, 500, 2400);  // servoPin에 연결된 서보모터를 초기화
  Serial.begin(115200);                 // 통신속도 설정
}
void loop() {
  adcRValue = analogRead(varRPin);  //아날로그 입력 0번 핀의 가변저항 값 읽음
  Serial.println("ADC 값 : " + (String)adcRValue);
  // 서보 제어
  pos = map(adcRValue, 0, 1023, 0, 180);  //읽어들인 값을 0~180사이로 매핑
  myServo.write(pos);
  delay(10);  // 서보모터가 동작할 시간여유
}