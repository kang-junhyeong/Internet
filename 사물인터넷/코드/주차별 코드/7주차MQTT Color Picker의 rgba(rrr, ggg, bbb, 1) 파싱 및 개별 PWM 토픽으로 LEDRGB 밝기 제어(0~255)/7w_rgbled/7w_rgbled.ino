const int rLedPin = 5;  // D1 3색 LED 중 빨간색 LED와 연결된 핀 번호 변수 정의
const int gLedPin = 4;  // D2 3색 LED 중 초록색 LED와 연결된 핀 번호 변수 정의
const int bLedPin = 0;  // D3 3색 LED 중 파란색 LED와 연결된 핀 번호 변수 정의

int rValue, gValue, bValue;

unsigned long lastTime;  //millis() 함수가 리턴한 이전 시간을 저장하는 변수

void setup() {

  analogWriteRange(255);  //또는 ,analogWriteResolution(8) 8비트 해상도

  pinMode(rLedPin, OUTPUT);  // rLED를 출력으로 설정
  pinMode(gLedPin, OUTPUT);  // gLED를 출력으로 설정
  pinMode(bLedPin, OUTPUT);  // bLED를 출력으로 설정

  digitalWrite(rLedPin, LOW);  //rLED에 LOW 출력(rLED 끄기)
  digitalWrite(gLedPin, LOW);  //gLED에 LOW 출력(gLED 끄기)
  digitalWrite(bLedPin, LOW);  //bLED에 LOW 출력(bLED 끄기)

  Serial.begin(115200);  // 시리얼 개방, 통신속도 설정

  randomSeed(analogRead(A0));
}

void loop() {

  if (millis() - lastTime > 500) {  //millis()함수가 리턴한 시간과 이전시간의 차가 0.5초이상이면
    lastTime = millis();            // 현재시간을 이전시간에 저장

    Serial.println("\n======================");
    rValue = random(256);  //0~255
    Serial.print("RGB : " + (String)rValue);
    analogWrite(rLedPin, rValue);

    gValue = random(256);  //0~255
    Serial.print(" " + (String)gValue);
    analogWrite(gLedPin, gValue);

    bValue = random(256);  //0~255
    Serial.println(" " + (String)bValue);
    analogWrite(bLedPin, bValue);
  }
}