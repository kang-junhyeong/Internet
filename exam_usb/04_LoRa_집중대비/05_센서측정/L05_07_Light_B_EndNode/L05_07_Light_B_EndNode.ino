/*
 * ==================================================================
 * 코드명   : L05_07_Light_B_EndNode
 * 분류     : [자체] LoRa 조도(BH1750) 요청/응답 (교재 실험 10-2 원시 Wire 방식)
 * 구현 기능: 엔드노드(115). "LIGHT"(또는 "LUX") 요청 → BH1750(0x23)을 Wire로 직접 읽어
 *            lux = (첫바이트*256 + 둘째바이트)/1.2 → "@LIGHT#123.3!" 회신. 센서 응답 없으면 "@ERR#NOSENSOR!"
 * 장/주차  : 14장 LoRa + 10장 I2C / 10·14주
 * 출처     : 자체 제작 (근거: original_code/CH10/CH10-02_BH1750Serial_book.txt, CH14-05_TxBiDirection_book.txt)
 * 준비 부품: NodeMCU 1, RYLR896 1, BH1750(GY-302) 1 (짝: L05_07_Light_A_Gateway)
 * 라이브러리: SoftwareSerial, Wire (모두 코어 내장) — BH1750 라이브러리 불필요
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            BH1750 VCC-3V3, GND-GND, SCL-D1(GPIO5), SDA-D2(GPIO4), ADDR-미연결/GND(0x23)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" — B 모니터 입력은 로컬 테스트(송신 안 함)
 * 입력 예시: [A 모니터] LIGHT
 * 예상 출력: [B 모니터] [수신] @GET#LIGHT! (from 116, RSSI -40)
 *                       lux : 123.33
 *                       [송신] @LIGHT#123.3!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 명령 이름 / 센서 주소는 lightSensorAddress (ADDR=VCC면 0x5C)
 * 원본 대비: 교재 무한대기 while → 100ms 타임아웃, endTransmission() 결과로 미연결 감지, 측정대기 180ms 추가
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // A 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
String CMD_LIGHT = "LIGHT";  // 요청/응답 이름
const int DECIMALS = 1;
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 블록 (LORA_PROTOCOL.md §3 그대로, 수정 불필요) =====
#include <SoftwareSerial.h>      // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                 // D6(GPIO12) ← LoRa TXD
#define TxPin 14                 // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin); // LoRa 모듈용 SoftwareSerial 객체 (교수님 객체명)
#define DEBUG true               // LoRa 응답 디버깅 용도
String rcvString = "";           // LoRa 모듈로부터 수신된 한 줄
int rxAddress = 0;               // 마지막 수신 메시지의 보낸 쪽 주소
int rxRSSI = 0;                  // 마지막 수신 세기(dBm)
int rxSNR = 0;                   // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";               // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);             // LoRa 모듈에 커맨드 전송
  long int time = millis();           // 현재시간 저장
  while ((time + timeout) > millis()) {   // 타임아웃 기간 동안 처리
    while (Serial2.available()) {     // 수신버퍼에 데이터가 있으면
      char c = Serial2.read();        // 1바이트 읽기
      response += c;                  // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);           // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);                                  // 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);                            // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);               // RF 파라미터
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);                   // 920.9MHz
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);     // 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // 네트워크 ID
  Serial.println("LoRa Ready !! (내 주소 " + String(MY_ADDRESS) + ", 상대 " + String(PEER_ADDRESS) + ")");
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
  if (c1 < 0 || c2 < 0) return "";                   // 형식이 깨진 줄 무시
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  if (c4 > 0) {
    rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
    rxSNR  = rcvString.substring(c4 + 1).toInt();
  }
  data.trim();
  return data;
}
// ===== LoRa 공통 블록 끝 =====
// ===== 프레임 도우미 (@CMD#VAL!, 프레임 문자는 [시험 수정 구간]) =====
String frameCmd = "";            // parseFrame() 결과: 명령 이름
String frameVal = "";            // parseFrame() 결과: 값

// 프레임 만들기: makeFrame("TEMP", "24.5") → "@TEMP#24.5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 분해: "@TEMP#24.5!" → frameCmd="TEMP", frameVal="24.5" (형식이 맞으면 true)
bool parseFrame(String s) {
  s.trim();
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.lastIndexOf(FRAME_END);
  if (st < 0 || sp < 0 || en < sp) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== 프레임 도우미 끝 =====
// 요청 해석 (B측): "@GET#TEMP!" / "TEMP" / "GET TEMP" / "temp" → "TEMP"
//   GET 이외 프레임(@SET#28! 등)은 명령 이름("SET")을 반환, 값은 frameVal 에 남음
String requestItem(String rx) {
  rx.trim();
  if (parseFrame(rx)) {
    String c = frameCmd;
    c.toUpperCase();
    if (c == "GET") {
      String v = frameVal;
      v.toUpperCase();
      return v;
    }
    return c;
  }
  frameVal = "";
  rx.toUpperCase();
  if (rx.startsWith("GET ")) {     // "GET TEMP" 평문도 허용
    rx = rx.substring(4);
    rx.trim();
  }
  return rx;
}
// ===== BH1750 조도 도우미 (교재 실험 10-2 원시 Wire 방식, 주소 0x23) =====
#include <Wire.h>                // I2C 라이브러리 (SCL=D1, SDA=D2)
byte lightSensorAddress = 0x23;  // 7비트 조도센서 주소 (ADDR 핀 GND/미연결)
byte lightSensorCmd = 0x10;      // continuously H-resolution mode
byte numReadByte = 2;            // 읽을 바이트 수
byte firstByte, secondByte;      // 읽은 2바이트

// 조도 읽기(lux). 센서가 응답하지 않으면 -1 반환
float readLux() {
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);                    // 측정 모드 커맨드
  if (Wire.endTransmission() != 0) return -1;   // ACK 없음 → 미연결/주소 틀림
  delay(180);                                    // H-resolution 측정 시간(최대 180ms)
  Wire.requestFrom(lightSensorAddress, numReadByte);
  unsigned long t0 = millis();
  while (Wire.available() < 2) {                 // 교재는 무한대기 → 100ms 타임아웃 추가
    if (millis() - t0 > 100) return -1;
  }
  firstByte = Wire.read();
  secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;  // 교재 계산식
}
// ===== BH1750 도우미 끝 =====

// 요청 이름 → 응답 프레임
String makeReply(String item) {
  if (item == CMD_LIGHT || item == "LUX") {
    float lux = readLux();
    if (lux < 0) {
      Serial.println("BH1750 응답 없음 (배선 SCL-D1, SDA-D2, 주소 0x23 확인)");
      return makeFrame("ERR", "NOSENSOR");
    }
    Serial.println("lux : " + String(lux));
    return makeFrame(CMD_LIGHT, String(lux, DECIMALS));
  }
  return makeFrame("ERR", "UNKNOWN");
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Wire.begin();              // I2C 시작 (SDA=D2, SCL=D1)
  Serial.println("L05_07 B: LIGHT 요청 대기");
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    loraSend(PEER_ADDRESS, makeReply(requestItem(rx)));
  }
  if (Serial.available()) {  // 로컬 테스트
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("[로컬 테스트] 응답 = " + makeReply(requestItem(cmd)));
  }
}
