// [공통 코드] SoftwareSerial Serial2 객체. setup에서 Serial2.begin(UART2_BAUD), loop에서 Serial2.read/print. TX/RX 교차, GND 공통.
// 헤더 자체에는 setup/loop 없음. 직접 업로드하지 말 것.
// 동일 이름의 헤더/객체/함수 중복 복사 금지.
#pragma once
#include <Arduino.h>
#include <SoftwareSerial.h>

// ===== [시험 수정 구간: 핀/보레이트] =====
#ifndef RxPin
#define RxPin 12    // D6(GPIO12) ← 상대방 TX
#endif
#ifndef TxPin
#define TxPin 14    // D5(GPIO14) → 상대방 RX
#endif
#ifndef UART2_BAUD
#define UART2_BAUD 9600   // 보드 간 보레이트 (안정: 9600, 빠름: 115200)
#endif
// ===== [수정 구간 끝] =====

SoftwareSerial Serial2(RxPin, TxPin);
