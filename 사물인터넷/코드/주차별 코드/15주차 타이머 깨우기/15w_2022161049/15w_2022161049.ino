const int redPin = 5; //D1
const int greenPin = 4; //D2
const int bluePin = 0; //D3
const int touchPin = 13; //D7

const unsigned long sTime = 4000000; //40000000;

int colorNum = 0;
int edgeMode = 0;
boolean prevState = LOW;
boolean currState = LOW;

void setColor(int num) {
  if (num == 0) {
    digitalWrite(redPin, HIGH);
    digitalWrite(greenPin, LOW);
    digitalWrite(bluePin, LOW);
    Serial.println("빨강색");
  }
  else if (num == 1) {
    digitalWrite(redPin, LOW);
    digitalWrite(greenPin, HIGH);
    digitalWrite(bluePin, LOW);
    Serial.println("초록색");
  }
  else if (num == 2) {
    digitalWrite(redPin, LOW);
    digitalWrite(greenPin, LOW);
    digitalWrite(bluePin, HIGH);
    Serial.println("파란색");
  }
  else if (num == 3) {
    digitalWrite(redPin, HIGH);
    digitalWrite(greenPin, HIGH);
    digitalWrite(bluePin, HIGH);
    Serial.println("백색");
  }
  else if (num == 4) {
    digitalWrite(redPin, LOW);
    digitalWrite(greenPin, LOW);
    digitalWrite(bluePin, LOW);
    Serial.println("꺼짐");
  }
}

void nextColor() {
  colorNum++;
  if (colorNum > 4) {
    colorNum = 0;
  }
  setColor(colorNum);
}

void setup() {
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);
  pinMode(touchPin, INPUT);

  Serial.begin(115200);
  edgeMode = 1;
  colorNum = 0;
  setColor(colorNum);
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');

    if (input == "1") {
      edgeMode = 1;
      Serial.println("하강 에지");
    }
    else if (input == "2") {
      edgeMode = 2;
      Serial.println("상승 에지");
    }
    else if (input == "3") {
      digitalWrite(redPin, LOW);
      digitalWrite(greenPin, LOW);
      digitalWrite(bluePin, LOW);
      Serial.println("40초 수면모드");
      delay(300);
      ESP.deepSleep(sTime);
    }
  }

  currState = digitalRead(touchPin);

  if (edgeMode == 1) {
    if (prevState == HIGH && currState == LOW) {
      nextColor();
      delay(50);
    }
  }
  else if (edgeMode == 2) {
    if (prevState == LOW && currState == HIGH) {
      nextColor();
      delay(50);
    }
  }

  prevState = currState;
}