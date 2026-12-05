/*
 * ==================================================================
 * 코드명   : S10_P1_A_Gateway
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET10 문제1 게이트웨이 [과제 그대로] (과제 14주(1))
 * 구현 기능: 터치스위치 입력(HIGH→LOW)마다 숫자 1 증가 → 엔드노드(1183)로 숫자 문자열 송신
 *            엔드노드에서 "reset" 수신 → 카운트 0 으로 초기화
 * 장/주차  : 14장 LoRa / 13주 (과제 14주(1) "LoRa를 사용한 센서 제어", task/14.png)
 * 출처     : survey/TASKS.md 14.png 전사, LORA_PROTOCOL.md §3, 교수님 original_code/CH14 sendData()/AT 설정 순서,
 *            교재 5장 터치 에지 검출(lastTouch/currentTouch) 구조
 * 준비 부품: NodeMCU 1, RYLR896 1, 터치스위치(IM120710023) 1   (상대 보드: S10_P1_B_EndNode)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  : RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            터치스위치 S-D4(GPIO2), V-3V3, G-GND (터치=LOW)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 1184(게이트웨이 = 전화번호+1) / 상대 1183(엔드노드 = 전화번호 끝 4자리) / NETWORKID 6
 * 메시지   : 게이트웨이→엔드노드 "1","2",... / 엔드노드→게이트웨이 "reset"
 * 입력 예시/예상 출력:
 *   [게이트웨이 1184 모니터]                 [엔드노드 1183 모니터]
 *   LoRa Ready !!                            LoRa Ready !!  (LCD 0, RGB 꺼짐)
 *   터치 → 카운트 1                           [수신] 1 (from 1184, RSSI -40) → LCD 1, RGB 빨강(R)
 *   [송신] 1
 *   터치 → 카운트 2 / [송신] 2                [수신] 2 ... → LCD 2, RGB 초록(G)
 *                                            > reset → LCD 0, RGB 꺼짐 / [송신] reset
 *   [수신] reset (from 1183) → 카운트 0 초기화
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소(자기 전화번호!), NETWORK_ID(6/7/8 중 지정값), 터치 핀
 * 원본 대비: 해당 없음(자체 작성).
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   1184    // 게이트웨이 주소 (전화번호 끝 4자리 + 1)
#define PEER_ADDRESS 1183    // 엔드노드 주소 (전화번호 끝 4자리)
#define NETWORK_ID   6       // 과제 "6,7,8" 중 지정값 — 두 보드 동일
#define FRAME_START  '@'     // (이 문제에서는 미사용 — 공통 블록용)
#define FRAME_SEP    '#'
#define FRAME_END    '!'
const int touchSensorPin = D4;   // 터치스위치 S (GPIO2)
// ===== [수정 구간 끝] =====

#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 수정 불필요) =====
#include <SoftwareSerial.h>
SoftwareSerial Serial2(RxPin, TxPin);   // LoRa 모듈용 소프트웨어 시리얼 (교수님 객체명 Serial2)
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

// [자체] 프레임 만들기: makeFrame("RES","46") → "@RES#46!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// [자체] 프레임 해석: "@CMD#VAL!" → frameCmd="CMD", frameVal="VAL" (형식이 틀리면 false)
String frameCmd = "";
String frameVal = "";
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== LoRa 공통 코드 블록 끝 =====

int lastTouch = HIGH;        // 이전 터치 상태 (터치 안 함 = HIGH)
int currentTouch = HIGH;     // 현재 터치 상태
int touchInputNum = 0;       // 터치 카운트 (교재 변수명)

void setup() {
  Serial.begin(115200);
  pinMode(touchSensorPin, INPUT);
  delay(200);
  Serial.println();
  loraSetup();
  Serial.println("게이트웨이(" + String(MY_ADDRESS) + ") 준비. 터치할 때마다 숫자 전송");
}

void loop() {
  // 1) 터치 하강에지(HIGH→LOW) 검출 → 카운트 증가 후 송신
  currentTouch = digitalRead(touchSensorPin);
  if (lastTouch == HIGH && currentTouch == LOW) {
    touchInputNum++;
    Serial.println("터치 → 카운트 " + String(touchInputNum));
    loraSend(PEER_ADDRESS, String(touchInputNum));   // 숫자만 전송 (예: AT+SEND=1183,1,3)
    delay(50);                                         // 떨림 방지
  }
  lastTouch = currentTouch;

  // 2) 엔드노드에서 "reset" 수신 → 카운트 초기화
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.print("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    if (rx.equalsIgnoreCase("reset")) {
      touchInputNum = 0;
      Serial.println(" → 카운트 0 초기화");
    } else {
      Serial.println(" → 알 수 없는 메시지");
    }
  }
}
