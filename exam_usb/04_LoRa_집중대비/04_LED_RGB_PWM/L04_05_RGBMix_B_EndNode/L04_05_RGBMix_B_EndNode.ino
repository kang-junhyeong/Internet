/*
 * ==================================================================
 * 코드명   : L04_05_RGBMix_B_EndNode
 * 분류     : [자체] 과제 8주(2) Color Picker RGB 제어를 MQTT 대신 LoRa로 (엔드노드 측)
 * 구현 기능: 엔드노드(B, 주소 115). 두 가지 형식을 받아 RGB LED를 PWM 혼합 색으로 표시.
 *              @RGB#255,0,128!          (프레임)
 *              rgba(255, 0, 128, 1)     (과제 8주 Color Picker 포맷, g·b 앞 공백 허용, 4번째 알파값 무시)
 *              rgb(255, 0, 128)         (알파 없는 형식도 허용)
 *            analogWriteRange(255) — 강의 [7주차 추가] RGB 랜덤 색과 같은 0~255 범위.
 *            회신: @ACK#RGB=r,g,b! / @ERR#FORMAT!(숫자 3개가 아님) / @ERR#RANGE!(0~255 밖) / @ERR#UNKNOWN!
 * 장/주차  : 14장 LoRa + 7장 아날로그 출력 / 과제 8주·14주
 * 출처     : survey/TASKS.md 8.png, original_code/CH07/CH07-06_RGB_RandomColor_lec.txt,
 *            LORA_PROTOCOL.md §3·§4·§5
 * 준비 부품: NodeMCU 1, RYLR896 1, RGB LED(캐소드 공통) 1 + 220Ω 3   (짝: L04_05_RGBMix_A_Gateway)
 * 라이브러리: SoftwareSerial(코어 내장)
 * 핀 연결  :
 *            | 장치          | NodeMCU 핀                    |
 *            | LoRa TXD      | D6 (GPIO12)                   |
 *            | LoRa RXD      | D5 (GPIO14)                   |
 *            | LoRa VDD      | 3V3                           |
 *            | RGB R / G / B | D1(GPIO5) / D2(GPIO4) / D3(GPIO0) 각 220Ω |
 *            | RGB 공통      | GND (애노드 공통이면 3V3 + COMMON_ANODE=true) |
 * 시리얼   : 115200 bps (B는 출력만)
 * 입력 예시: (A 모니터에서) rgba(255, 0, 128, 1) / @RGB#0,255,0! / 255 255 0
 * 예상 출력:
 *   [A 모니터]                              [B 모니터]
 *   > @RGB#0,255,0!                         [수신] @RGB#0,255,0! (보낸 주소 116, RSSI -40)
 *   [송신] @RGB#0,255,0!                    RGB : 0 255 0
 *   [수신] @ACK#RGB=0,255,0! (RSSI -39)     [송신] @ACK#RGB=0,255,0!
 *   결과: 성공 → RGB=0,255,0
 *   > rgba(10, 20)                          [수신] rgba(10, 20) …
 *   [송신] rgba(10, 20)                     형식 오류: 숫자 3개 필요
 *   [수신] @ERR#FORMAT! (RSSI -39)          [송신] @ERR#FORMAT!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, RGB 핀, COMMON_ANODE
 * 원본 대비: 강의 RGB 랜덤 색(analogWriteRange(255), analogWrite) 구조 사용, 입력만 LoRa 문자열 파싱
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * 주의     : D3(GPIO0) 부팅 시 HIGH 필요 (교재 회로와 동일)
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
const int rLedPin = 5;  // D1 빨간색
const int gLedPin = 4;  // D2 초록색
const int bLedPin = 0;  // D3 파란색
const boolean COMMON_ANODE = false;  // 애노드 공통 RGB LED면 true (값 반전 255-v)
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 그대로 — 수정하지 말 것) =====
#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 쪽 주소 (loraReceive()가 채움)
int rxRSSI = 0;              // 마지막 수신 신호세기 RSSI (dBm, 0에 가까울수록 강함)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = ""; //LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command); // LoRa 모듈에 커맨드 전송
  long int time = millis(); // 현재시간을 저장
  while( (time+timeout) > millis()) { //타임아웃 기간 동안 처리
    while(Serial2.available()) { //수신버퍼에 수신 데이터가 있는지 확인
      char c = Serial2.read(); //버퍼에서 1바이트 읽어오기
      response+=c; //응답 문자열 만들기
    }
  }
  if(debug) { //디버그가 참이면
    Serial.print(response); // 응답 문자열을 시리얼 모니터에 출력
  }
  return response; // 응답 문자열 반환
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
  delay(300);   // 전송 완료 대기 (교재 300~500ms). 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전 (교수님 원본은 세 번째 콤마 기준 → 데이터에 콤마 있으면 잘림)
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소 (전역 int)
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  // RSSI, SNR (필요 시)
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
// ===== 공통 코드 블록 끝 =====

int rValue = 0, gValue = 0, bValue = 0;   // 현재 색 값 (0~255)
int parsedR, parsedG, parsedB;            // parseRGB() 결과

// 문자열이 숫자로만 되어 있는지 ("-5"도 숫자로 인정 → 범위 오류로 처리)
boolean isNumber(String s) {
  if (s.length() == 0) return false;
  for (int i = 0; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (i == 0 && c == '-' && s.length() > 1) continue;
    if (c < '0' || c > '9') return false;
  }
  return true;
}

// "255, 0, 128" 또는 "255,0,128,1" 에서 앞의 숫자 3개를 꺼냄
// 반환: 0 성공, 1 형식 오류, 2 범위 오류
int parseRGB(String list) {
  int c1 = list.indexOf(',');
  int c2 = list.indexOf(',', c1 + 1);
  if (c1 < 0 || c2 < 0) return 1;                     // 콤마 2개 이상 필요
  int c3 = list.indexOf(',', c2 + 1);                 // 4번째 값(알파) 있으면 그 앞까지
  String sr = list.substring(0, c1);
  String sg = list.substring(c1 + 1, c2);
  String sb = (c3 < 0) ? list.substring(c2 + 1) : list.substring(c2 + 1, c3);
  sr.trim(); sg.trim(); sb.trim();                    // ggg, bbb 앞 공백 제거
  if (!isNumber(sr) || !isNumber(sg) || !isNumber(sb)) return 1;
  parsedR = sr.toInt(); parsedG = sg.toInt(); parsedB = sb.toInt();
  if (parsedR < 0 || parsedR > 255 || parsedG < 0 || parsedG > 255 || parsedB < 0 || parsedB > 255) return 2;
  return 0;
}

// RGB LED에 PWM 값 출력 (강의 RGB 랜덤 색과 같은 analogWrite 방식)
void setRGB(int r, int g, int b) {
  rValue = r; gValue = g; bValue = b;
  if (COMMON_ANODE) { r = 255 - r; g = 255 - g; b = 255 - b; }
  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
  Serial.println("RGB : " + String(rValue) + " " + String(gValue) + " " + String(bValue));
}

// ===== [시험 수정 구간: 명령 처리] =====
void processRx(String rx) {
  Serial.println("[수신] " + rx + " (보낸 주소 " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
  String list = "";
  String low = rx;
  low.toLowerCase();
  if (rx.startsWith("@") && rx.endsWith("!") && rx.indexOf('#') > 0) {      // @RGB#r,g,b!
    String name = rx.substring(1, rx.indexOf('#'));
    name.toUpperCase();
    if (name != "RGB") {
      Serial.println("알 수 없는 이름: " + name);
      loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
      return;
    }
    list = rx.substring(rx.indexOf('#') + 1, rx.length() - 1);
  }
  else if ((low.startsWith("rgba(") || low.startsWith("rgb(")) && rx.endsWith(")")) {  // rgba(r, g, b, 1)
    list = rx.substring(rx.indexOf('(') + 1, rx.length() - 1);
  }
  else {
    Serial.println("알 수 없는 형식");
    loraSend(PEER_ADDRESS, "@ERR#UNKNOWN!");
    return;
  }

  int result = parseRGB(list);
  if (result == 1) {
    Serial.println("형식 오류: 숫자 3개 필요");
    loraSend(PEER_ADDRESS, "@ERR#FORMAT!");
  } else if (result == 2) {
    Serial.println("범위 오류: 각 값 0~255");
    loraSend(PEER_ADDRESS, "@ERR#RANGE!");
  } else {
    setRGB(parsedR, parsedG, parsedB);
    loraSend(PEER_ADDRESS, "@ACK#RGB=" + String(rValue) + "," + String(gValue) + "," + String(bValue) + "!");
  }
}
// ===== [명령 처리 끝] =====

void setup() {
  Serial.begin(115200);
  analogWriteRange(255);     // 0~255 (Color Picker 값 범위와 같게) — 강의 RGB 랜덤 색과 동일
  pinMode(rLedPin, OUTPUT);
  pinMode(gLedPin, OUTPUT);
  pinMode(bLedPin, OUTPUT);
  setRGB(0, 0, 0);           // 시작은 꺼짐
  loraSetup();               // LoRa 모듈 설정 (주소 115)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) processRx(rx);
}
