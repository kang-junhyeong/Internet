const int ledPin = 14;  // LED에 연결된 핀 번호 변수 정의
const int rLedPin = 5;  // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4;  // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0;  // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의

volatile char data;  // 수신 문자를 저장하기 위한 변수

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

void loop() {
  switch (data) {  // 읽어온 데이터에 따라 분기
    case '1':
      digitalWrite(ledPin, HIGH);  // LED 켜기
      break;
    case '2':
      digitalWrite(ledPin, LOW);  // LED 끄기
      break;
    case '3':                       // 3색 LED 중 빨간색 켜기
      digitalWrite(rLedPin, HIGH);  //rLED 켜기
      digitalWrite(gLedPin, LOW);   //gLED 끄기
      digitalWrite(bLedPin, LOW);   //bLED 끄기
      break;
    case '4':                       // 3색 LED 중 초록색 켜기
      digitalWrite(rLedPin, LOW);   //rLED 끄기
      digitalWrite(gLedPin, HIGH);  //gLED 켜기
      digitalWrite(bLedPin, LOW);   //bLED 끄기
      break;
    case '5':                       // 3색 LED 중 파란색 켜기
      digitalWrite(rLedPin, LOW);   //rLED 끄기
      digitalWrite(gLedPin, LOW);   //gLED 끄기
      digitalWrite(bLedPin, HIGH);  //bLED 켜기
      break;
    case '6':                      // 3색 LED 끄기
      digitalWrite(rLedPin, LOW);  //LED 끄기
      digitalWrite(gLedPin, LOW);  //gLED 끄기
      digitalWrite(bLedPin, LOW);  //bLED 끄기
      break;
  }
}

void serialEvent() {     // 수신버퍼에 데이터가 있을 때 마다 호출되는 콜백 함수
  data = Serial.read();  // 버퍼에서 1바이트 읽어오기
  Serial.println(data);  // 시리얼 모니터에 값 출력
}