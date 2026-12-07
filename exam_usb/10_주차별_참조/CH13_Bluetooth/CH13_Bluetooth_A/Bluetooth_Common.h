// [공통 코드] SoftwareSerial Serial3 객체. setup에서 Serial3.begin(BT_BAUD); loop에서 Serial3.read/print. HC-06 TXD→D6, RXD→D7.
// 헤더 자체에는 setup/loop 없음. 직접 업로드하지 말 것.
// 동일 이름의 헤더/객체/함수 중복 복사 금지.
#pragma once
#include <Arduino.h>
#include <SoftwareSerial.h>
#ifndef RxPin
#define RxPin 12 // D6
#endif
#ifndef TxPin
#define TxPin 13 // D7
#endif
SoftwareSerial Serial3(RxPin, TxPin);
