/*
 * ==================================================================
 * 코드명   : T14_01_A_Gateway_Poll
 * 분류     : [자체] 과제 해답(자체 작성) — 과제 14주(1) "LoRa를 사용한 센서 제어" 게이트웨이 (폴링판)
 * 구현 기능: 터치스위치 입력이 HIGH→LOW 로 바뀔 때마다(터치 순간) 숫자 1 증가 → 엔드노드(1183)로 숫자 전송 (예 "3")
 *            엔드노드가 "reset" 을 보내면 카운트 0 으로 초기화
 * 장/주차  : 14장 LoRa (+5장 디지털 입력) / 과제 14주(1) (task/14.png)
 * 출처     : survey/TASKS.md 14.png, LORA_PROTOCOL.md §3(공통 블록)·§5(핀), 교수님 original_code/CH14 sendData()/AT 설정 순서
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 1   (상대 보드: T14_01_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치스위치 S-D4(GPIO2), V-3V3, R(GND)-GND  (터치 없으면 HIGH, 터치하면 LOW)
 *            ※ D4 는 부팅 시 HIGH 여야 하는 핀 → 리셋/전원 인가 순간에는 터치하지 말 것
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 1184(게이트웨이=전화번호+1) / 상대 1183(엔드노드=전화번호 끝 4자리) / NETWORKID 6
 * 메시지   : A→B 숫자 문자열 "1","2",...  /  B→A "reset"
 * 입력 예시/예상 출력:
 *   [게이트웨이 1184 모니터]                 [엔드노드 1183 모니터]
 *   LoRa Ready !!                            LoRa Ready !!
 *   (터치) [터치] 카운트 1                    [수신] 1 (from 1184, RSSI -41) → LCD 1, RGB 빨강(R)
 *          [송신] 1
 *   (터치) [터치] 카운트 2                    [수신] 2 (from 1184, RSSI -40) → LCD 2, RGB 초록(G)
 *          [송신] 2
 *   [수신] reset (from 1183, RSSI -40)        > reset → LCD 0, RGB 꺼짐
 *   터치 입력 초기화 → 카운트 0                [송신] reset
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → MY_ADDRESS/PEER_ADDRESS(자기 전화번호), NETWORK_ID(6/7/8 중 분반 값), 터치 핀
 * 원본 대비: 해당 없음(자체 작성). 터치 검출은 loop 폴링(이전값 HIGH, 현재값 LOW). 인터럽트판은 T14_02_A_Gateway_Int.
 *            ※ loraSend() 안의 delay(300) 동안 들어온 아주 빠른 연속 터치는 놓칠 수 있음 → 인터럽트판 사용.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 게이트웨이 주소 (과제: 전화번호 끝 4자리 + 1)
#define PEER_ADDRESS 1183    // 엔드노드 주소 (과제: 전화번호 끝 4자리)
#define NETWORK_ID   6       // 과제 "6,7,8" → 분반/조에서 정한 값 하나. 두 보드 반드시 동일
const int touchSensorPin = D4;          // 터치스위치 S (GPIO2)
const unsigned long DEBOUNCE_MS = 50;   // 입력 변화 후 이 시간 동안 재변화 무시 (채터링 방지)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기. 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== LoRa 공통 코드 블록 끝 =====

int touchInputNum = 0;            // 터치 횟수 (= 엔드노드로 보내는 숫자)
int lastTouchState = HIGH;        // 이전 터치 입력 값 (터치 안 함 = HIGH)
unsigned long lastChangeTime = 0; // 마지막 입력 변화 시각

void setup() {
  Serial.begin(115200);           // 시리얼 모니터 통신속도
  delay(100);
  Serial.println();
  pinMode(touchSensorPin, INPUT); // 터치센서를 입력으로 설정
  lastTouchState = digitalRead(touchSensorPin);
  loraSetup();                    // AT, RESET, PARAMETER, BAND 920.9MHz, ADDRESS, NETWORKID
  Serial.println("게이트웨이(" + String(MY_ADDRESS) + ") 준비: 터치할 때마다 숫자를 엔드노드(" +
                 String(PEER_ADDRESS) + ")로 전송");
}

void loop() {
  // 1) 터치 하강 에지(HIGH→LOW) 검출 → 카운트 증가 → LoRa 송신
  int touchState = digitalRead(touchSensorPin);
  if (touchState != lastTouchState && millis() - lastChangeTime > DEBOUNCE_MS) {
    lastChangeTime = millis();
    if (lastTouchState == HIGH && touchState == LOW) {   // HIGH → LOW = 터치 순간
      touchInputNum++;
      Serial.println("[터치] 카운트 " + String(touchInputNum));
      loraSend(PEER_ADDRESS, String(touchInputNum));       // 예) AT+SEND=1183,1,3
    }
    lastTouchState = touchState;
  }

  // 2) 엔드노드에서 온 메시지 처리 ("reset" → 카운트 0)
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rx.equalsIgnoreCase("reset")) {
      touchInputNum = 0;
      Serial.println("터치 입력 초기화 → 카운트 0");
    }
  }
}
