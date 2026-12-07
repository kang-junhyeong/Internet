const int touchSensorPin=2; // D4 터치센서에 연결된 핀 번호 변수 정의
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의

boolean lastTouch=LOW; //이전 터치스위치 상태
boolean currentTouch=LOW; //현재 터치스위치 상태
int touchInputNum=0; //터치센서 입력 횟수를 저장하는 변수 선언
char choice='1'; // 디폴트 값(하강에지에서 색변화)

void setup() {
  pinMode(touchSensorPin, INPUT); // 터치센서를 입력으로 설정
  pinMode(rLedPin, OUTPUT); // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW); //rLED에 LOW 출력 (rLED 끄기)
  digitalWrite(gLedPin, LOW); //gLED에 LOW 출력 (gLED 끄기)
  digitalWrite(bLedPin, LOW); //bLED에 LOW 출력 (bLED 끄기)
  Serial.begin(115200); // 시리얼모니터와 통신속도 설정
  Serial.println("========================================="); // 문자열 출력
  Serial.println("1. 하강에지 (falling edge), 디폴트 "); // 문자열 출력
  Serial.println("2. 상승에지 (Rising edge)"); // 문자열 출력
  Serial.println("3. 상승과 하강에지 (change) "); // 문자열 출력
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)"); // 문자열 출력
  Serial.println("========================================="); // 문자열 출력
}

void RGBLED_Display(int Num){
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW); //rLED 끄기
      digitalWrite(gLedPin, LOW); //gLED 끄기
      digitalWrite(bLedPin, LOW); //bLED 끄기
      break;
    case 1 :
      digitalWrite(rLedPin, HIGH); //rLED 켜기
      digitalWrite(gLedPin, LOW); //gLED 끄기
      digitalWrite(bLedPin, LOW); //bLED 끄기
      break;
    case 2 :
      digitalWrite(rLedPin, LOW); //rLED 끄기
      digitalWrite(gLedPin, HIGH); //gLED 켜기
      digitalWrite(bLedPin, LOW); //bLED 끄기
      break;
    case 3 :
      digitalWrite(rLedPin, LOW); //rLED 끄기
      digitalWrite(gLedPin, LOW); //gLED 끄기
      digitalWrite(bLedPin, HIGH); //bLED 켜기
      break;
  }
}

void loop() {
  if(Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read(); //수신 버퍼에서 1바이트 읽어오기
  }

  currentTouch=digitalRead(touchSensorPin); //현재 터치스위치 상태 읽음
  if (currentTouch != lastTouch) { // 현재 상태가 이전 상태와 다르면
    switch (choice) {
      case '1' : if (!currentTouch) touchInputNum++;
        break;
      case '2' : if (currentTouch) touchInputNum++;
        break;
      case '3' : touchInputNum++;
        break;
    }
    if(touchInputNum == 4) touchInputNum=0; // 터치입력이 4의 배수이면 초기화
    RGBLED_Display(touchInputNum); //RGB LED에 순차적으로 HIGH 출력
                                   //(0:끄기, 1:빨간색, 2:초록색, 3:파란색)
  }
  lastTouch=currentTouch; //이전 터치스위치 상태를 현재 터치스위치 상태로 변경
}