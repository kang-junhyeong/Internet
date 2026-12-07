const int varR = 0; // 가변저항과 연결된 핀 번호 변수 정의
const int rLedPin = 5; // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4; // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0; // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의
int colorSelect = 0; // 색 값을 저장하는 변수 선언

void setup() {
  pinMode(rLedPin, OUTPUT); // rLED를 출력 설정
  pinMode(gLedPin, OUTPUT); // gLED를 출력 설정
  pinMode(bLedPin, OUTPUT); // bLED를 출력 설정

  digitalWrite(rLedPin, LOW); // rLED에 LOW 출력 (rLED 끄기)
  digitalWrite(gLedPin, LOW); // gLED에 LOW 출력 (gLED 끄기)
  digitalWrite(bLedPin, LOW); // bLED에 LOW 출력 (bLED 끄기)
  Serial.begin(115200); // 시리얼 개방, 통신속도 설정
}

void loop() {
  int getVarR = analogRead(varR); // 아날로그 입력 핀에서 AD값 읽음
  Serial.print((String)getVarR + "=>");

  if (getVarR <= 204) colorSelect = 0;
  else if (getVarR <= 409) colorSelect = 1;
  else if (getVarR <= 614) colorSelect = 2;
  else if (getVarR <= 819) colorSelect = 3;
  else if (getVarR <= 1023) colorSelect = 4;
  RGBLED_Display(colorSelect); // RGB LED색 출력
                               // (0: 꺼짐, 1: 빨간색, 2: 초록색, 3: 파란색, 4: 백색)

  delay(500); // 500ms 지연
}

void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW); // rLED 끄기
      digitalWrite(gLedPin, LOW); // gLED 끄기
      digitalWrite(bLedPin, LOW); // bLED 끄기
      Serial.println("LED 끄기");
      break;
    case 1 :
      digitalWrite(rLedPin, HIGH); // rLED 켜기
      digitalWrite(gLedPin, LOW); // gLED 끄기
      digitalWrite(bLedPin, LOW); // bLED 끄기
      Serial.println("빨강색 LED ON");
      break;
    case 2 :
      digitalWrite(rLedPin, LOW); // rLED 끄기
      digitalWrite(gLedPin, HIGH); // gLED 켜기
      digitalWrite(bLedPin, LOW); // bLED 끄기
      Serial.println("초록색 LED ON");
      break;
    case 3 :
      digitalWrite(rLedPin, LOW); // rLED 끄기
      digitalWrite(gLedPin, LOW); // gLED 끄기
      digitalWrite(bLedPin, HIGH); // bLED 켜기
      Serial.println("파랑색 LED ON");
      break;
    case 4 :
      digitalWrite(rLedPin, HIGH); // rLED 켜기
      digitalWrite(gLedPin, HIGH); // gLED 켜기
      digitalWrite(bLedPin, HIGH); // bLED 켜기
      Serial.println("백색 LED ON");
      break;
  }
}