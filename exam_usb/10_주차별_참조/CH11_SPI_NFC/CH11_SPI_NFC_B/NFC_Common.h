// [공통 코드] RC522 SPI 객체. setup에서 SPI.begin(); mfrc522.PCD_Init(); loop에서 카드 감지/읽기/쓰기. 3.3V; D5/D6/D7 SPI, D8 SS, D0 RST.
// 헤더 자체에는 setup/loop 없음. 직접 업로드하지 말 것.
// 동일 이름의 헤더/객체/함수 중복 복사 금지.
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#ifndef SS_PIN
#define SS_PIN 15 // D8
#endif
#ifndef RST_PIN
#define RST_PIN 16 // D0
#endif
MFRC522 mfrc522(SS_PIN, RST_PIN);
