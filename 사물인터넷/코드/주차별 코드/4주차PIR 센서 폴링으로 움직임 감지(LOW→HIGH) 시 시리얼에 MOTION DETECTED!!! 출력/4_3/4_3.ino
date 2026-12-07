const int rLedPin = 5;
const int gLedPin = 4;
const int bLedPin = 0;

String StringPayload = "";
boolean catchFrame = false;

void RGBLED_Display(int Num) {
  switch (Num) {
    case 0 :
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("LED 끄기");
      break;
    case 1 :
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, LOW);
      Serial.println("빨간색 LED ON");
      break;
    case 2 :
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, LOW);
      Serial.println("초록색 LED ON");
      break;
    case 3 :
      digitalWrite(rLedPin, LOW);
      digitalWrite(gLedPin, LOW);
      digitalWrite(bLedPin, HIGH);
      Serial.println("파란색 LED ON");
      break;
    case 4 :
      digitalWrite(rLedPin, HIGH);
      digitalWrite(gLedPin, HIGH);
      digitalWrite(bLedPin, HIGH);
      Serial.println("백색 LED ON");
      break;
  }
}

void setup() {
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);

  digitalWrite(rLedPin, LOW);
  digitalWrite(gLedPin, LOW);
  digitalWrite(bLedPin, LOW);
  Serial.begin(115200);
}

void loop() {
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch != '\n') {
      StringPayload += ch;
    }
    else {
      catchFrame = true;
    }
  }

  if (catchFrame) {
    Serial.println(" 입력 명령 :" + StringPayload);
    int color = StringPayload.toInt();
    RGBLED_Display(color);
    catchFrame = false;
    StringPayload = "";
  }
}