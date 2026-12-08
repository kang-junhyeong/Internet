// [공통 코드] sendData / loraSetup / loraSend / loraReceive. 호출 위치: setup=loraSetup; loop=loraSend/loraReceive. RYLR896 3.3V, TXD→D6, RXD→D5, GND 공통.
// 헤더 자체에는 setup/loop 없음. 직접 업로드하지 말 것.
// 동일 이름의 헤더/객체/함수 중복 복사 금지.
#pragma once
#include <Arduino.h>
#include <SoftwareSerial.h>

// ===== [시험 수정 구간] =====
#ifndef MY_ADDRESS
#define MY_ADDRESS   115    // [수정] 이 보드 주소 (A=게이트웨이 보통 116, B=엔드노드 보통 115)
#endif
#ifndef PEER_ADDRESS
#define PEER_ADDRESS 116    // [수정] 상대방 주소
#endif
#ifndef NETWORK_ID
#define NETWORK_ID   6      // [수정] 두 보드 동일 (분반별 6·7·8)
#endif
// ===== [수정 구간 끝] =====

#ifndef RxPin
#define RxPin 12            // D6(GPIO12) ← LoRa TXD
#endif
#ifndef TxPin
#define TxPin 14            // D5(GPIO14) → LoRa RXD
#endif
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI    = 0;
int rxSNR     = 0;

// AT 명령 전송 후 timeout(ms) 동안 응답 수집 (교수님 원본 — 수정 금지)
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) Serial.print(response);
  return response;
}

// LoRa 초기 설정 (AT 명령 순서 고정 — 수정 금지)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n",                    300, DEBUG);
  sendData("AT+RESET\r\n",             300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n",300, DEBUG);
  sendData("AT+BAND=920900000\r\n",    300, DEBUG);
  sendData("AT+ADDRESS="  + String(MY_ADDRESS)  + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대방에게 문자열 전송
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 수신 → payload 반환. 수신 없거나 +OK/+ERR이면 "" 반환
// 길이 필드 기반 → 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1  = rcvString.indexOf(',');
  int c2  = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
