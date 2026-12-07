// [전역]
#include <Servo.h>
Servo myServo;
const int servoPin = 13;  // D7 (오렌지 선)
const int pwmLedPin = 14; // D5

// [setup]
pinMode(pwmLedPin, OUTPUT);
analogWriteRange(1023);          // 0~1023 (0~255면 255로 변경)
myServo.attach(servoPin, 500, 2400);

// [loop] 사용 예시
// 1) LED PWM 밝기 출력 (0~1023)
analogWrite(pwmLedPin, 512);

// 2) 가변저항(0~1023) -> 서보 각도(0~180) 매핑
int adc = analogRead(A0);
int angle = map(adc, 0, 1023, 0, 180);
myServo.write(angle);
delay(15);