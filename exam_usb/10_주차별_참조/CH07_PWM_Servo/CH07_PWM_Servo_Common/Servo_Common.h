// [공통 코드] Servo myServo 객체. setup에서 myServo.attach(servoPin,500,2400); loop에서 myServo.write(angle). 별도 적정 전원 및 공통 GND.
// 헤더 자체에는 setup/loop 없음. 직접 업로드하지 말 것.
// 동일 이름의 헤더/객체/함수 중복 복사 금지.
#pragma once
#include <Arduino.h>
#include <Servo.h>
#ifndef SERVO_PIN
#define SERVO_PIN 13 // D7
#endif
const int servoPin = SERVO_PIN;
Servo myServo;
